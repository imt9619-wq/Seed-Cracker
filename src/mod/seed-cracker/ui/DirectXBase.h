#pragma once

#include <dxgi.h>

class ModUI;

struct SwapChainMethods {
    void* present = nullptr;
    void* present1 = nullptr;
    void* resizeBuffers = nullptr;
    void* resizeBuffers1 = nullptr;
};

class DirectXBase {
public:
    virtual ~DirectXBase();

    bool probe();
    [[nodiscard]] SwapChainMethods const& methods() const;

    [[nodiscard]] virtual char const* name() const = 0;
    virtual bool matches(IDXGISwapChain* swapChain) const = 0;
    virtual bool render(IDXGISwapChain* swapChain, ModUI& ui) = 0;
    virtual void releaseFrameResources() = 0;
    virtual void shutdown() = 0;

protected:
    [[nodiscard]] virtual wchar_t const* probeClassName() const = 0;
    virtual bool createProbeSwapChain(void* window) = 0;
    virtual void destroyProbeSwapChain() = 0;
    void readMethods(void* swapChain);

    void* probeSwapChain_ = nullptr;

private:
    SwapChainMethods methods_{};
};
