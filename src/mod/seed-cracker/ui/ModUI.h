#pragma once

#include "FinderEventHandler.h"
#include "UiEventHandler.h"
#include "component/MenuComponent.h"


namespace ll::io {
class Logger;
}

class ModUI {
    friend class UiEventHandler;
    void drawMenu();
    void installInput(void* window);
    void removeInput();
    void confineCursor(bool confine) const;
    void drainUiEvents();

    FinderEventQueue* finderEventQueue_ = nullptr;
    UiEventQueue* uiEventQueue_ = nullptr;

    MenuComponent menu_component_;
    void* context_ = nullptr;
    void* window_ = nullptr;
    void* previousWndProc_ = nullptr;
    bool graphicsReady_ = false;
    bool visible_ = true;
    bool cursorShown_ = false;
public:
    bool start(ll::io::Logger const& logger, FinderEventQueue* finderEventQueue, UiEventQueue* uiEventQueue);
    void stop();

    bool initialize(void* window, void* device, void* context);
    void shutdownGraphics();
    void invalidateDeviceObjects() const;
    void render(void* context, void* renderTarget);
    [[nodiscard]] bool graphicsReady() const;
    long long handleMessage(void* window, unsigned int message, unsigned long long wParam, long long lParam);
};
