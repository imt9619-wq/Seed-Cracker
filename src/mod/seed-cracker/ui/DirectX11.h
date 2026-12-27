#pragma once

#include "DirectXBase.h"
#include <d3d11.h>

class DirectX11 : public DirectXBase {
public:
    [[nodiscard]] char const* name() const override;
    bool matches(IDXGISwapChain* swapChain) const override;
    bool render(IDXGISwapChain* swapChain, ModUI& ui) override;
    void releaseFrameResources() override;
    void shutdown() override;

    [[nodiscard]] void* device() const;
    [[nodiscard]] void* context() const;

protected:
    [[nodiscard]] wchar_t const* probeClassName() const override;
    bool createProbeSwapChain(void* window) override;
    void destroyProbeSwapChain() override;

private:
    bool attach(IDXGISwapChain* swapChain);
    bool cacheFrameResources(IDXGISwapChain* swapChain);

    void* device_ = nullptr;
    void* context_ = nullptr;
    void* probeDevice_ = nullptr;
    void* probeContext_ = nullptr;

    ID3D11RenderTargetView* renderTarget_ = nullptr;
};
