#pragma once

#include "DirectXBase.h"
#include <d3d11.h>
#include <dxgi1_4.h>
#include <vector>

class DirectX12 : public DirectXBase {
    struct D12FrameResourcesOnBuffer {
        ID3D11RenderTargetView* renderTarget;
        ID3D11Resource* wrapped;
    };
    struct D12FrameResources {
        std::vector<D12FrameResourcesOnBuffer> preBuf;
        IDXGISwapChain3* swapChain3;
    };
public:
    [[nodiscard]] char const* name() const override;
    bool matches(IDXGISwapChain* swapChain) const override;
    bool render(IDXGISwapChain* swapChain, ModUI& ui) override;
    void releaseFrameResources() override;
    void shutdown() override;

    [[nodiscard]] void* executeCommandLists() const;
    void setCommandQueue(void* commandQueue);
    [[nodiscard]] bool hasCommandQueue() const;

    [[nodiscard]] void* device() const;
    [[nodiscard]] void* context() const;

protected:
    [[nodiscard]] wchar_t const* probeClassName() const override;
    bool createProbeSwapChain(void* window) override;
    void destroyProbeSwapChain() override;

private:
    bool attach(IDXGISwapChain* swapChain);
    bool cacheFrameResources(IDXGISwapChain* swapChain);

    void* executeCommandLists_ = nullptr;
    void* commandQueue_ = nullptr;
    void* device_ = nullptr;
    void* context_ = nullptr;
    void* on12Device_ = nullptr;

    void* probeFactory_ = nullptr;
    void* probeDevice_ = nullptr;
    void* probeQueue_ = nullptr;
    D12FrameResources frameResources_{};
    bool frameResourcesReady_ = false;
};
