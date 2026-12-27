#include "SwapChainHook.h"
#include "ModUI.h"

#include <d3d12.h>
#include <dxgi1_4.h>
#include <objbase.h>

namespace {
using PresentFn = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain*, UINT, UINT);
using Present1Fn = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain1*, UINT, UINT, DXGI_PRESENT_PARAMETERS const*);
using ResizeBuffersFn = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain*, UINT, UINT, UINT, DXGI_FORMAT, UINT);
using ResizeBuffers1Fn = HRESULT(STDMETHODCALLTYPE*)(
    IDXGISwapChain3*,
    UINT,
    UINT,
    UINT,
    DXGI_FORMAT,
    UINT,
    UINT const*,
    IUnknown* const*
);
using ExecuteCommandListsFn = void(STDMETHODCALLTYPE*)(ID3D12CommandQueue*, UINT, ID3D12CommandList* const*);

PresentFn originalPresent11 = nullptr;
PresentFn originalPresent12 = nullptr;
Present1Fn originalPresent1_11 = nullptr;
Present1Fn originalPresent1_12 = nullptr;
ResizeBuffersFn originalResize11 = nullptr;
ResizeBuffersFn originalResize12 = nullptr;
ResizeBuffers1Fn originalResize1_11 = nullptr;
ResizeBuffers1Fn originalResize1_12 = nullptr;
ExecuteCommandListsFn originalExecuteCommandLists = nullptr;

void (*overlayLog)(char const*) = nullptr;
bool loggedPresent = false;

void logOnce(char const* message) {
    if (loggedPresent || overlayLog == nullptr) {
        return;
    }
    loggedPresent = true;
    overlayLog(message);
}

HRESULT STDMETHODCALLTYPE present11Detour(IDXGISwapChain* swapChain, UINT syncInterval, UINT flags) {
    logOnce("Present is being called");
    SwapChainHook::instance().onPresent(swapChain);
    return originalPresent11(swapChain, syncInterval, flags);
}

HRESULT STDMETHODCALLTYPE present12Detour(IDXGISwapChain* swapChain, UINT syncInterval, UINT flags) {
    logOnce("Present is being called");
    SwapChainHook::instance().onPresent(swapChain);
    return originalPresent12(swapChain, syncInterval, flags);
}

HRESULT STDMETHODCALLTYPE present1_11Detour(
    IDXGISwapChain1* swapChain,
    UINT syncInterval,
    UINT flags,
    DXGI_PRESENT_PARAMETERS const* parameters
) {
    logOnce("Present1 is being called");
    SwapChainHook::instance().onPresent(swapChain);
    return originalPresent1_11(swapChain, syncInterval, flags, parameters);
}

HRESULT STDMETHODCALLTYPE present1_12Detour(
    IDXGISwapChain1* swapChain,
    UINT syncInterval,
    UINT flags,
    DXGI_PRESENT_PARAMETERS const* parameters
) {
    logOnce("Present1 is being called");
    SwapChainHook::instance().onPresent(swapChain);
    return originalPresent1_12(swapChain, syncInterval, flags, parameters);
}

HRESULT STDMETHODCALLTYPE resize11Detour(
    IDXGISwapChain* swapChain,
    UINT bufferCount,
    UINT width,
    UINT height,
    DXGI_FORMAT format,
    UINT flags
) {
    SwapChainHook::instance().onBeforeResize();
    return originalResize11(swapChain, bufferCount, width, height, format, flags);
}

HRESULT STDMETHODCALLTYPE resize12Detour(
    IDXGISwapChain* swapChain,
    UINT bufferCount,
    UINT width,
    UINT height,
    DXGI_FORMAT format,
    UINT flags
) {
    SwapChainHook::instance().onBeforeResize();
    return originalResize12(swapChain, bufferCount, width, height, format, flags);
}

HRESULT STDMETHODCALLTYPE resize1_11Detour(
    IDXGISwapChain3* swapChain,
    UINT bufferCount,
    UINT width,
    UINT height,
    DXGI_FORMAT format,
    UINT flags,
    UINT const* creationNodeMask,
    IUnknown* const* presentQueue
) {
    SwapChainHook::instance().onBeforeResize();
    return originalResize1_11(swapChain, bufferCount, width, height, format, flags, creationNodeMask, presentQueue);
}

HRESULT STDMETHODCALLTYPE resize1_12Detour(
    IDXGISwapChain3* swapChain,
    UINT bufferCount,
    UINT width,
    UINT height,
    DXGI_FORMAT format,
    UINT flags,
    UINT const* creationNodeMask,
    IUnknown* const* presentQueue
) {
    SwapChainHook::instance().onBeforeResize();
    return originalResize1_12(swapChain, bufferCount, width, height, format, flags, creationNodeMask, presentQueue);
}

void STDMETHODCALLTYPE executeCommandListsDetour(
    ID3D12CommandQueue* commandQueue,
    UINT commandListCount,
    ID3D12CommandList* const* commandLists
) {
    SwapChainHook::instance().onExecuteCommandLists(commandQueue);
    originalExecuteCommandLists(commandQueue, commandListCount, commandLists);
}
} // namespace

SwapChainHook& SwapChainHook::instance() {
    static SwapChainHook hook;
    return hook;
}

void SwapChainHook::bind(ModUI* ui) {
    ui_ = ui;
}

bool SwapChainHook::probe() {
    HRESULT const comStatus = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    bool const releaseCom = SUCCEEDED(comStatus);

    bool const found11 = d3d11_.probe();
    bool const found12 = d3d12_.probe();

    if (releaseCom) {
        CoUninitialize();
    }
    return found11 || found12;
}

void SwapChainHook::shutdown() {
    d3d11_.shutdown();
    d3d12_.shutdown();
    active_ = nullptr;
    ui_ = nullptr;
    loggedRenderer_ = false;
}

DirectX11& SwapChainHook::d3d11() {
    return d3d11_;
}

DirectX12& SwapChainHook::d3d12() {
    return d3d12_;
}

void SwapChainHook::onPresent(void* swapChainPtr) {
    if (ui_ == nullptr || swapChainPtr == nullptr) {
        return;
    }
    auto* swapChain = static_cast<IDXGISwapChain*>(swapChainPtr);
    if (active_ == nullptr) {
        if (d3d12_.matches(swapChain)) {
            active_ = &d3d12_;
        } else if (d3d11_.matches(swapChain)) {
            active_ = &d3d11_;
        }
        if (active_ != nullptr && !loggedRenderer_ && overlayLog != nullptr) {
            loggedRenderer_ = true;
            overlayLog(active_->name());
        }
    }

    if (active_ != nullptr) {
        active_->render(swapChain, *ui_);
    }
}

void SwapChainHook::onBeforeResize() const {
    if (active_ != nullptr) {
        active_->releaseFrameResources();
    }
    if (ui_ != nullptr) {
        ui_->invalidateDeviceObjects();
    }
}

void SwapChainHook::onExecuteCommandLists(void* commandQueue) {
    d3d12_.setCommandQueue(commandQueue);
}

void setOverlayLog(void (*log)(char const* message)) {
    overlayLog = log;
}

void* present11DetourAddress() { return reinterpret_cast<void*>(&present11Detour); }
void* present12DetourAddress() { return reinterpret_cast<void*>(&present12Detour); }
void* present1_11DetourAddress() { return reinterpret_cast<void*>(&present1_11Detour); }
void* present1_12DetourAddress() { return reinterpret_cast<void*>(&present1_12Detour); }
void* resize11DetourAddress() { return reinterpret_cast<void*>(&resize11Detour); }
void* resize12DetourAddress() { return reinterpret_cast<void*>(&resize12Detour); }
void* resize1_11DetourAddress() { return reinterpret_cast<void*>(&resize1_11Detour); }
void* resize1_12DetourAddress() { return reinterpret_cast<void*>(&resize1_12Detour); }
void* executeCommandListsDetourAddress() { return reinterpret_cast<void*>(&executeCommandListsDetour); }

void** originalPresent11Slot() { return reinterpret_cast<void**>(&originalPresent11); }
void** originalPresent12Slot() { return reinterpret_cast<void**>(&originalPresent12); }
void** originalPresent1_11Slot() { return reinterpret_cast<void**>(&originalPresent1_11); }
void** originalPresent1_12Slot() { return reinterpret_cast<void**>(&originalPresent1_12); }
void** originalResize11Slot() { return reinterpret_cast<void**>(&originalResize11); }
void** originalResize12Slot() { return reinterpret_cast<void**>(&originalResize12); }
void** originalResize1_11Slot() { return reinterpret_cast<void**>(&originalResize1_11); }
void** originalResize1_12Slot() { return reinterpret_cast<void**>(&originalResize1_12); }
void** originalExecuteCommandListsSlot() { return reinterpret_cast<void**>(&originalExecuteCommandLists); }

void resetSwapChainHooks() {
    originalPresent11 = nullptr;
    originalPresent12 = nullptr;
    originalPresent1_11 = nullptr;
    originalPresent1_12 = nullptr;
    originalResize11 = nullptr;
    originalResize12 = nullptr;
    originalResize1_11 = nullptr;
    originalResize1_12 = nullptr;
    originalExecuteCommandLists = nullptr;
    overlayLog = nullptr;
    loggedPresent = false;
}
