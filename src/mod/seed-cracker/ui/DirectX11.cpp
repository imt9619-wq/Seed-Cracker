#include "DirectX11.h"
#include "ModUI.h"

#include <d3d11.h>
#include <dxgi.h>

char const* DirectX11::name() const {
    return "D3D11";
}

wchar_t const* DirectX11::probeClassName() const {
    return L"LeviSeedCrackerD3D11Probe";
}

void* DirectX11::device() const {
    return device_;
}

void* DirectX11::context() const {
    return context_;
}

bool DirectX11::createProbeSwapChain(void* window) {
    DXGI_SWAP_CHAIN_DESC description{};
    description.BufferCount = 1;
    description.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    description.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    description.OutputWindow = static_cast<HWND>(window);
    description.SampleDesc.Count = 1;
    description.Windowed = TRUE;
    description.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    D3D_FEATURE_LEVEL featureLevel = D3D_FEATURE_LEVEL_11_0;
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    IDXGISwapChain* swapChain = nullptr;
    HRESULT const result = D3D11CreateDeviceAndSwapChain(
        nullptr,
        D3D_DRIVER_TYPE_HARDWARE,
        nullptr,
        0,
        &featureLevel,
        1,
        D3D11_SDK_VERSION,
        &description,
        &swapChain,
        &device,
        nullptr,
        &context
    );

    probeDevice_ = device;
    probeContext_ = context;
    probeSwapChain_ = swapChain;
    return SUCCEEDED(result) && swapChain != nullptr;
}

void DirectX11::destroyProbeSwapChain() {
    if (probeContext_ != nullptr) {
        static_cast<ID3D11DeviceContext*>(probeContext_)->Release();
        probeContext_ = nullptr;
    }
    if (probeDevice_ != nullptr) {
        static_cast<ID3D11Device*>(probeDevice_)->Release();
        probeDevice_ = nullptr;
    }
    if (probeSwapChain_ != nullptr) {
        static_cast<IDXGISwapChain*>(probeSwapChain_)->Release();
        probeSwapChain_ = nullptr;
    }
}

bool DirectX11::matches(void* swapChainPointer) const {
    auto* swapChain = static_cast<IDXGISwapChain*>(swapChainPointer);
    ID3D11Device* device = nullptr;
    bool const matched = SUCCEEDED(swapChain->GetDevice(__uuidof(ID3D11Device), reinterpret_cast<void**>(&device)));
    if (device != nullptr) {
        device->Release();
    }
    return matched;
}

bool DirectX11::attach(void* swapChainPointer) {
    if (device_ != nullptr && context_ != nullptr) {
        return true;
    }

    auto* swapChain = static_cast<IDXGISwapChain*>(swapChainPointer);
    ID3D11Device* device = nullptr;
    if (FAILED(swapChain->GetDevice(__uuidof(ID3D11Device), reinterpret_cast<void**>(&device))) || device == nullptr) {
        return false;
    }

    ID3D11DeviceContext* context = nullptr;
    device->GetImmediateContext(&context);
    device_ = device;
    context_ = context;
    return context_ != nullptr;
}

bool DirectX11::render(void* swapChainPointer, ModUI& ui) {
    if (!attach(swapChainPointer)) {
        return false;
    }

    auto* swapChain = static_cast<IDXGISwapChain*>(swapChainPointer);
    if (!ui.graphicsReady()) {
        DXGI_SWAP_CHAIN_DESC description{};
        if (FAILED(swapChain->GetDesc(&description))) {
            return false;
        }
        if (!ui.initialize(description.OutputWindow, device_, context_)) {
            return false;
        }
    }

    ID3D11Texture2D* backBuffer = nullptr;
    if (FAILED(swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&backBuffer))) || backBuffer == nullptr) {
        return false;
    }

    ID3D11RenderTargetView* renderTarget = nullptr;
    HRESULT const created = static_cast<ID3D11Device*>(device_)->CreateRenderTargetView(backBuffer, nullptr, &renderTarget);
    backBuffer->Release();
    if (FAILED(created) || renderTarget == nullptr) {
        return false;
    }

    ui.render(context_, renderTarget);
    renderTarget->Release();
    return true;
}

void DirectX11::releaseFrameResources() {}

void DirectX11::shutdown() {
    releaseFrameResources();
    if (context_ != nullptr) {
        static_cast<ID3D11DeviceContext*>(context_)->Release();
        context_ = nullptr;
    }
    if (device_ != nullptr) {
        static_cast<ID3D11Device*>(device_)->Release();
        device_ = nullptr;
    }
}
