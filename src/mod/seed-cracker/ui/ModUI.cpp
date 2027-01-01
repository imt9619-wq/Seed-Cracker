#include "ModUI.h"
#include "SwapChainHook.h"

#include "ll/api/io/Logger.h"
#include "ll/api/memory/Hook.h"

#include <d3d11.h>
#include <windows.h>

#include <imgui.h>
#include <backends/imgui_impl_dx11.h>
#include <backends/imgui_impl_win32.h>

#include <vector>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

namespace {
ll::io::Logger const* uiLogger = nullptr;
ModUI* activeUi = nullptr;

struct InstalledHook {
    void* target = nullptr;
    void* detour = nullptr;
};

std::vector<InstalledHook> installedHooks;

void logLine(char const* message) {
    if (uiLogger != nullptr) {
        uiLogger->info("{}", message);
    }
}

bool installOne(void* target, void* detour, void** original, char const* name, ll::io::Logger const& logger) {
    if (target == nullptr) {
        logger.warn("{} address was not found", name);
        return false;
    }
    for (InstalledHook const& installed : installedHooks) {
        if (installed.target == target) {
            logger.info("{} shares an address already hooked at {}", name, target);
            return true;
        }
    }

    int const status = ll::memory::hook(target, detour, original, ll::memory::HookPriority::Normal);
    if (*original == nullptr) {
        logger.error("failed to hook {} at {}, status {}", name, target, status);
        return false;
    }

    installedHooks.push_back(InstalledHook{target, detour});
    logger.info("hooked {} at {}", name, target);
    return true;
}

LRESULT CALLBACK menuWndProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    if (activeUi != nullptr) {
        return activeUi->handleMessage(window, message, wParam, lParam);
    }
    return DefWindowProcW(window, message, wParam, lParam);
}
} // namespace

bool ModUI::start(ll::io::Logger const& logger, CrackerEventQueue* finderEventQueue, UiEventQueue* uiEventQueue) {
    finderEventQueue_ = finderEventQueue;
    uiEventQueue_ = uiEventQueue;

    uiLogger = &logger;
    activeUi = this;
    setOverlayLog(&logLine);

    SwapChainHook& hook = SwapChainHook::instance();
    hook.bind(this);
    if (!hook.probe()) {
        logger.error("could not create a dummy swap chain");
        return false;
    }

    SwapChainMethods const& d3d11 = hook.d3d11().methods();
    SwapChainMethods const& d3d12 = hook.d3d12().methods();

    bool const present11 = installOne(d3d11.present, present11DetourAddress(), originalPresent11Slot(), "D3D11 Present", logger);
    bool const present12 = installOne(d3d12.present, present12DetourAddress(), originalPresent12Slot(), "D3D12 Present", logger);
    bool const present1_11 = installOne(d3d11.present1, present1_11DetourAddress(), originalPresent1_11Slot(), "D3D11 Present1", logger);
    bool const present1_12 = installOne(d3d12.present1, present1_12DetourAddress(), originalPresent1_12Slot(), "D3D12 Present1", logger);
    bool const resize11 = installOne(d3d11.resizeBuffers, resize11DetourAddress(), originalResize11Slot(), "D3D11 ResizeBuffers", logger);
    bool const resize12 = installOne(d3d12.resizeBuffers, resize12DetourAddress(), originalResize12Slot(), "D3D12 ResizeBuffers", logger);
    bool const resize1_11 = installOne(d3d11.resizeBuffers1, resize1_11DetourAddress(), originalResize1_11Slot(), "D3D11 ResizeBuffers1", logger);
    bool const resize1_12 = installOne(d3d12.resizeBuffers1, resize1_12DetourAddress(), originalResize1_12Slot(), "D3D12 ResizeBuffers1", logger);
    bool const execute = installOne(
        hook.d3d12().executeCommandLists(),
        executeCommandListsDetourAddress(),
        originalExecuteCommandListsSlot(),
        "D3D12 ExecuteCommandLists",
        logger
    );

    bool const present = present11 || present12;
    bool const present1 = present1_11 || present1_12;
    bool const resize = resize11 || resize12 || resize1_11 || resize1_12;
    if (!((present || present1) && resize && (execute || present11))){
        return false;
    }
    return true;
}

void ModUI::drainUiEvents() {
    if (uiEventQueue_ == nullptr) {
        return;
    }
    UiEventHandler::Event ev;
    while (uiEventQueue_->try_dequeue(ev)) {
        if (ev) {
            ev(*this);
        }
    }
}

void ModUI::stop() {
    for (InstalledHook const& installed : installedHooks) {
        ll::memory::unhook(installed.target, installed.detour);
    }
    installedHooks.clear();

    shutdownGraphics();
    SwapChainHook::instance().shutdown();
    resetSwapChainHooks();
    menu_component_.configCollapse_.finders.clear();
    menu_component_.foundStructures_.foundStructures.clear();
    menu_component_.foundBiomes_.foundBiomes.clear();
    menu_component_.searcherConfig_.available_devices_.clear();
    menu_component_.searcherConfig_.defaultOpts = SearchOpts{};
    menu_component_.searcherConfig_.currentOpts = SearchOpts{};
    menu_component_.foundSeed_ = 0;
    menu_component_.hasFoundSeed_ = false;
    menu_component_.uiLog_.logs_.clear();
    menu_component_.debugCollapse_.structureEnqueueCount = nullptr;
    menu_component_.debugCollapse_.biomeEnqueueCount = nullptr;
    menu_component_.debugCollapse_.searchedCount = nullptr;
    menu_component_.debugCollapse_.cachedBiomesChunksCount = nullptr;
    finderEventQueue_ = nullptr;
    uiEventQueue_ = nullptr;
    activeUi = nullptr;
    uiLogger = nullptr;
}

bool ModUI::initialize(void* window, void* device, void* context) {
    if (graphicsReady_) {
        return true;
    }
    if (window == nullptr || device == nullptr || context == nullptr) {
        return false;
    }

    IMGUI_CHECKVERSION();
    context_ = ImGui::CreateContext();
    ImGui::SetCurrentContext(static_cast<ImGuiContext*>(context_));
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;

    if (!ImGui_ImplWin32_Init(window) || !ImGui_ImplDX11_Init(static_cast<ID3D11Device*>(device), static_cast<ID3D11DeviceContext*>(context))) {
        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext(static_cast<ImGuiContext*>(context_));
        context_ = nullptr;
        return false;
    }

    window_ = window;
    installInput(window);
    graphicsReady_ = true;
    if (uiLogger != nullptr) {
        uiLogger->info("ImGui overlay initialized");
    }
    return true;
}

void ModUI::shutdownGraphics() {
    if (!graphicsReady_ && context_ == nullptr) {
        return;
    }

    removeInput();
    confineCursor(false);
    if (graphicsReady_) {
        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
    }
    if (context_ != nullptr) {
        ImGui::DestroyContext(static_cast<ImGuiContext*>(context_));
        context_ = nullptr;
    }
    graphicsReady_ = false;
    window_ = nullptr;
}

void ModUI::invalidateDeviceObjects() const {
    if (graphicsReady_) {
        ImGui_ImplDX11_InvalidateDeviceObjects();
    }
}

void ModUI::render(void* context, void* renderTarget) {
    if (!graphicsReady_ || context == nullptr || renderTarget == nullptr) {
        return;
    }

    ImGui::SetCurrentContext(static_cast<ImGuiContext*>(context_));
    HWND window = static_cast<HWND>(window_);
    bool const gameFocused = window != nullptr && GetForegroundWindow() == window;
    if (visible_ && gameFocused) {
        confineCursor(true);
        SetCursor(LoadCursorW(nullptr, IDC_ARROW));
        if (!cursorShown_) {
            while (ShowCursor(TRUE) < 0) {
            }
            cursorShown_ = true;
        }
    } else {
        if (cursorShown_) {
            while (ShowCursor(FALSE) >= 0) {
            }
            cursorShown_ = false;
        }
        confineCursor(gameFocused);
    }

    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
    drainUiEvents();
    if (visible_) {
        drawMenu();
    }
    ImGui::Render();

    auto* deviceContext = static_cast<ID3D11DeviceContext*>(context);
    auto* target = static_cast<ID3D11RenderTargetView*>(renderTarget);
    deviceContext->OMSetRenderTargets(1, &target, nullptr);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
}

bool ModUI::graphicsReady() const {
    return graphicsReady_;
}

void ModUI::drawMenu() {
    ImGui::SetNextWindowSize(ImVec2(420.0f, 520.0f), ImGuiCond_FirstUseEver);
    ImGui::Begin("Seed Cracker");
    menu_component_.render(finderEventQueue_);
    ImGui::End();
}


void ModUI::installInput(void* window) {
    previousWndProc_ = reinterpret_cast<void*>(SetWindowLongPtrW(
        static_cast<HWND>(window),
        GWLP_WNDPROC,
        reinterpret_cast<LONG_PTR>(&menuWndProc)
    ));
}

long long ModUI::handleMessage(void* windowPointer, unsigned int message, unsigned long long wParam, long long lParam) {
    HWND window = static_cast<HWND>(windowPointer);
    WNDPROC previous = previousWndProc_ != nullptr
        ? reinterpret_cast<WNDPROC>(previousWndProc_)
        : DefWindowProcW;

    if (message == WM_KEYDOWN && wParam == VK_INSERT && (lParam & (1LL << 30)) == 0) {
        visible_ = !visible_;
    }

    if (graphicsReady_ && visible_) {
        ImGui::SetCurrentContext(static_cast<ImGuiContext*>(context_));
        if (ImGui_ImplWin32_WndProcHandler(window, message, wParam, lParam) != 0) {
            return 1;
        }

        ImGuiIO const& io = ImGui::GetIO();
        bool const mouseMessage = message >= WM_MOUSEFIRST && message <= WM_MOUSELAST;
        bool const keyMessage = message == WM_KEYDOWN || message == WM_KEYUP || message == WM_CHAR
            || message == WM_SYSKEYDOWN || message == WM_SYSKEYUP;
        if ((mouseMessage && io.WantCaptureMouse) || (keyMessage && io.WantCaptureKeyboard)) {
            return 1;
        }
    }

    return CallWindowProcW(previous, window, message, wParam, lParam);
}

void ModUI::confineCursor(bool confine) const {
    HWND window = static_cast<HWND>(window_);
    if (!confine || window == nullptr) {
        ClipCursor(nullptr);
        return;
    }

    RECT client{};
    if (!GetClientRect(window, &client)) {
        return;
    }

    POINT topLeft{client.left, client.top};
    POINT bottomRight{client.right, client.bottom};
    ClientToScreen(window, &topLeft);
    ClientToScreen(window, &bottomRight);

    RECT clip{topLeft.x, topLeft.y, bottomRight.x, bottomRight.y};
    ClipCursor(&clip);
}

void ModUI::removeInput() {
    if (window_ != nullptr && previousWndProc_ != nullptr) {
        SetWindowLongPtrW(static_cast<HWND>(window_), GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(previousWndProc_));
    }
    previousWndProc_ = nullptr;
}

void ModUI::sendToUi(const UiEventHandler::Event& event) const {
    if (uiEventQueue_ != nullptr) {
        uiEventQueue_->enqueue(event);
    }
}