#pragma once

#include "DirectXBase.h"

class DirectX12 : public DirectXBase {
public:
    char const* name() const override;
    bool matches(void* swapChain) const override;
    bool render(void* swapChain, ModUI& ui) override;
    void releaseFrameResources() override;
    void shutdown() override;

    void* executeCommandLists() const;
    void setCommandQueue(void* commandQueue);
    bool hasCommandQueue() const;

    void* device() const;
    void* context() const;

protected:
    wchar_t const* probeClassName() const override;
    bool createProbeSwapChain(void* window) override;
    void destroyProbeSwapChain() override;

private:
    bool attach(void* swapChain);

    void* executeCommandLists_ = nullptr;
    void* commandQueue_ = nullptr;
    void* device_ = nullptr;
    void* context_ = nullptr;
    void* on12Device_ = nullptr;

    void* probeFactory_ = nullptr;
    void* probeDevice_ = nullptr;
    void* probeQueue_ = nullptr;
};
