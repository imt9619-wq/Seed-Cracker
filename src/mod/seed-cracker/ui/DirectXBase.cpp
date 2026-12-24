#include "DirectXBase.h"

#include <dxgi1_4.h>
#include <windows.h>

DirectXBase::~DirectXBase() = default;

SwapChainMethods const& DirectXBase::methods() const {
    return methods_;
}

void DirectXBase::readMethods(void* swapChainPointer) {
    auto* swapChain = static_cast<IDXGISwapChain*>(swapChainPointer);
    void** vtable = *reinterpret_cast<void***>(swapChain);
    methods_.present = vtable[8];
    methods_.resizeBuffers = vtable[13];

    IDXGISwapChain1* swapChain1 = nullptr;
    if (SUCCEEDED(swapChain->QueryInterface(__uuidof(IDXGISwapChain1), reinterpret_cast<void**>(&swapChain1)))
        && swapChain1 != nullptr) {
        void** vtable1 = *reinterpret_cast<void***>(swapChain1);
        methods_.present1 = vtable1[22];
        swapChain1->Release();
    }

    IDXGISwapChain3* swapChain3 = nullptr;
    if (SUCCEEDED(swapChain->QueryInterface(__uuidof(IDXGISwapChain3), reinterpret_cast<void**>(&swapChain3)))
        && swapChain3 != nullptr) {
        void** vtable3 = *reinterpret_cast<void***>(swapChain3);
        methods_.resizeBuffers1 = vtable3[39];
        swapChain3->Release();
    }
}

bool DirectXBase::probe() {
    wchar_t const* className = probeClassName();
    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.lpfnWndProc = DefWindowProcW;
    windowClass.hInstance = GetModuleHandleW(nullptr);
    windowClass.lpszClassName = className;

    if (RegisterClassExW(&windowClass) == 0 && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return false;
    }

    const HWND window = CreateWindowExW(
        0,
        className,
        L"",
        WS_OVERLAPPEDWINDOW,
        0,
        0,
        100,
        100,
        nullptr,
        nullptr,
        windowClass.hInstance,
        nullptr
    );
    if (window == nullptr) {
        UnregisterClassW(className, windowClass.hInstance);
        return false;
    }

    bool const created = createProbeSwapChain(window);
    if (created && probeSwapChain_ != nullptr) {
        readMethods(probeSwapChain_);
    }

    destroyProbeSwapChain();
    probeSwapChain_ = nullptr;
    DestroyWindow(window);
    UnregisterClassW(className, windowClass.hInstance);
    return created && methods_.present != nullptr;
}
