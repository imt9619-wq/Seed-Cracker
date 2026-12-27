#pragma once

#include "DirectX11.h"
#include "DirectX12.h"

class ModUI;

class SwapChainHook {
public:
    static SwapChainHook& instance();

    void bind(ModUI* ui);
    bool probe();
    void shutdown();

    DirectX11& d3d11();
    DirectX12& d3d12();

    void onPresent(void* swapChain);
    void onBeforeResize() const;
    void onExecuteCommandLists(void* commandQueue);

private:
    DirectX11 d3d11_{};
    DirectX12 d3d12_{};
    DirectXBase* active_ = nullptr;
    ModUI* ui_ = nullptr;
    bool loggedRenderer_ = false;
};

void setOverlayLog(void (*log)(char const* message));

void* present11DetourAddress();
void* present12DetourAddress();
void* present1_11DetourAddress();
void* present1_12DetourAddress();
void* resize11DetourAddress();
void* resize12DetourAddress();
void* resize1_11DetourAddress();
void* resize1_12DetourAddress();
void* executeCommandListsDetourAddress();

void** originalPresent11Slot();
void** originalPresent12Slot();
void** originalPresent1_11Slot();
void** originalPresent1_12Slot();
void** originalResize11Slot();
void** originalResize12Slot();
void** originalResize1_11Slot();
void** originalResize1_12Slot();
void** originalExecuteCommandListsSlot();

void resetSwapChainHooks();
