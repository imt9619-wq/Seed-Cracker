#include "DirectX12.h"
#include "ModUI.h"

#include <d3d11.h>
#include <d3d11on12.h>
#include <d3d12.h>
#include <dxgi1_4.h>

char const* DirectX12::name() const {
    return "D3D12";
}

wchar_t const* DirectX12::probeClassName() const {
    return L"LeviSeedCrackerD3D12Probe";
}

void* DirectX12::executeCommandLists() const {
    return executeCommandLists_;
}

void* DirectX12::device() const {
    return device_;
}

void* DirectX12::context() const {
    return context_;
}

bool DirectX12::hasCommandQueue() const {
    return commandQueue_ != nullptr;
}

void DirectX12::setCommandQueue(void* commandQueue) {
    if (commandQueue_ != nullptr || commandQueue == nullptr) {
        return;
    }

    auto* queue = static_cast<ID3D12CommandQueue*>(commandQueue);
    D3D12_COMMAND_QUEUE_DESC const description = queue->GetDesc();
    if (description.Type != D3D12_COMMAND_LIST_TYPE_DIRECT) {
        return;
    }

    queue->AddRef();
    commandQueue_ = queue;
}

bool DirectX12::createProbeSwapChain(void* window) {
    IDXGIFactory2* factory = nullptr;
    ID3D12Device* device = nullptr;
    ID3D12CommandQueue* commandQueue = nullptr;
    IDXGISwapChain1* swapChain = nullptr;

    if (FAILED(CreateDXGIFactory1(__uuidof(IDXGIFactory2), reinterpret_cast<void**>(&factory)))
        || FAILED(D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, __uuidof(ID3D12Device), reinterpret_cast<void**>(&device)))) {
        if (factory != nullptr) {
            factory->Release();
        }
        if (device != nullptr) {
            device->Release();
        }
        return false;
    }

    D3D12_COMMAND_QUEUE_DESC queueDescription{};
    queueDescription.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    if (FAILED(device->CreateCommandQueue(
            &queueDescription,
            __uuidof(ID3D12CommandQueue),
            reinterpret_cast<void**>(&commandQueue)
        ))) {
        device->Release();
        factory->Release();
        return false;
    }

    void** queueVtable = *reinterpret_cast<void***>(commandQueue);
    executeCommandLists_ = queueVtable[10];

    DXGI_SWAP_CHAIN_DESC1 description{};
    description.Width = 100;
    description.Height = 100;
    description.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    description.SampleDesc.Count = 1;
    description.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    description.BufferCount = 2;
    description.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

    bool const created = SUCCEEDED(factory->CreateSwapChainForHwnd(
        commandQueue,
        static_cast<HWND>(window),
        &description,
        nullptr,
        nullptr,
        &swapChain
    ));

    probeFactory_ = factory;
    probeDevice_ = device;
    probeQueue_ = commandQueue;
    probeSwapChain_ = swapChain;
    return created && swapChain != nullptr;
}

void DirectX12::destroyProbeSwapChain() {
    if (probeSwapChain_ != nullptr) {
        static_cast<IDXGISwapChain1*>(probeSwapChain_)->Release();
        probeSwapChain_ = nullptr;
    }
    if (probeQueue_ != nullptr) {
        static_cast<ID3D12CommandQueue*>(probeQueue_)->Release();
        probeQueue_ = nullptr;
    }
    if (probeDevice_ != nullptr) {
        static_cast<ID3D12Device*>(probeDevice_)->Release();
        probeDevice_ = nullptr;
    }
    if (probeFactory_ != nullptr) {
        static_cast<IDXGIFactory2*>(probeFactory_)->Release();
        probeFactory_ = nullptr;
    }
}

bool DirectX12::matches(void* swapChainPointer) const {
    auto* swapChain = static_cast<IDXGISwapChain*>(swapChainPointer);
    ID3D12Device* device = nullptr;
    bool const matched = SUCCEEDED(swapChain->GetDevice(__uuidof(ID3D12Device), reinterpret_cast<void**>(&device)));
    if (device != nullptr) {
        device->Release();
    }
    return matched;
}

bool DirectX12::attach(void* swapChainPointer) {
    if (device_ != nullptr && context_ != nullptr && on12Device_ != nullptr) {
        return true;
    }
    if (commandQueue_ == nullptr) {
        return false;
    }

    auto* swapChain = static_cast<IDXGISwapChain*>(swapChainPointer);
    ID3D12Device* d3d12Device = nullptr;
    if (FAILED(swapChain->GetDevice(__uuidof(ID3D12Device), reinterpret_cast<void**>(&d3d12Device))) || d3d12Device == nullptr) {
        return false;
    }

    IUnknown* queue = static_cast<IUnknown*>(commandQueue_);
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    HRESULT const created = D3D11On12CreateDevice(
        d3d12Device,
        D3D11_CREATE_DEVICE_BGRA_SUPPORT,
        nullptr,
        0,
        &queue,
        1,
        0,
        &device,
        &context,
        nullptr
    );
    d3d12Device->Release();
    if (FAILED(created) || device == nullptr || context == nullptr) {
        return false;
    }

    ID3D11On12Device* on12Device = nullptr;
    if (FAILED(device->QueryInterface(__uuidof(ID3D11On12Device), reinterpret_cast<void**>(&on12Device))) || on12Device == nullptr) {
        context->Release();
        device->Release();
        return false;
    }

    device_ = device;
    context_ = context;
    on12Device_ = on12Device;
    return true;
}

bool DirectX12::render(void* swapChainPointer, ModUI& ui) {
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

    UINT bufferIndex = 0;
    IDXGISwapChain3* swapChain3 = nullptr;
    if (SUCCEEDED(swapChain->QueryInterface(__uuidof(IDXGISwapChain3), reinterpret_cast<void**>(&swapChain3))) && swapChain3 != nullptr) {
        bufferIndex = swapChain3->GetCurrentBackBufferIndex();
        swapChain3->Release();
    }

    ID3D12Resource* backBuffer = nullptr;
    if (FAILED(swapChain->GetBuffer(bufferIndex, __uuidof(ID3D12Resource), reinterpret_cast<void**>(&backBuffer))) || backBuffer == nullptr) {
        return false;
    }

    D3D11_RESOURCE_FLAGS flags{};
    flags.BindFlags = D3D11_BIND_RENDER_TARGET;
    ID3D11Resource* wrapped = nullptr;
    HRESULT const wrappedResult = static_cast<ID3D11On12Device*>(on12Device_)->CreateWrappedResource(
        backBuffer,
        &flags,
        D3D12_RESOURCE_STATE_PRESENT,
        D3D12_RESOURCE_STATE_PRESENT,
        __uuidof(ID3D11Resource),
        reinterpret_cast<void**>(&wrapped)
    );
    backBuffer->Release();
    if (FAILED(wrappedResult) || wrapped == nullptr) {
        return false;
    }

    ID3D11RenderTargetView* renderTarget = nullptr;
    HRESULT const created = static_cast<ID3D11Device*>(device_)->CreateRenderTargetView(wrapped, nullptr, &renderTarget);
    if (FAILED(created) || renderTarget == nullptr) {
        wrapped->Release();
        return false;
    }

    auto* on12Device = static_cast<ID3D11On12Device*>(on12Device_);
    on12Device->AcquireWrappedResources(&wrapped, 1);
    ui.render(context_, renderTarget);
    on12Device->ReleaseWrappedResources(&wrapped, 1);
    static_cast<ID3D11DeviceContext*>(context_)->Flush();

    renderTarget->Release();
    wrapped->Release();
    return true;
}

void DirectX12::releaseFrameResources() {}

void DirectX12::shutdown() {
    releaseFrameResources();
    if (on12Device_ != nullptr) {
        static_cast<ID3D11On12Device*>(on12Device_)->Release();
        on12Device_ = nullptr;
    }
    if (context_ != nullptr) {
        static_cast<ID3D11DeviceContext*>(context_)->Release();
        context_ = nullptr;
    }
    if (device_ != nullptr) {
        static_cast<ID3D11Device*>(device_)->Release();
        device_ = nullptr;
    }
    if (commandQueue_ != nullptr) {
        static_cast<ID3D12CommandQueue*>(commandQueue_)->Release();
        commandQueue_ = nullptr;
    }
}
