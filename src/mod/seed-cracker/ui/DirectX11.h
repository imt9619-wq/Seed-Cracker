#pragma once

#include "DirectXBase.h"

class DirectX11 : public DirectXBase {
public:
    char const* name() const override;
    bool matches(void* swapChain) const override;
    bool render(void* swapChain, ModUI& ui) override;
    void releaseFrameResources() override;
    void shutdown() override;

    void* device() const;
    void* context() const;

protected:
    wchar_t const* probeClassName() const override;
    bool createProbeSwapChain(void* window) override;
    void destroyProbeSwapChain() override;

private:
    bool attach(void* swapChain);

    void* device_ = nullptr;
    void* context_ = nullptr;
    void* probeDevice_ = nullptr;
    void* probeContext_ = nullptr;
};
