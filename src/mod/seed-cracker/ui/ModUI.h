#pragma once

#include "CrackerEventHandler.h"
#include "UiEventHandler.h"
#include "component/Menu.h"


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

    CrackerEventQueue* finderEventQueue_ = nullptr;
    UiEventQueue* uiEventQueue_ = nullptr;

    Menu menu_component_;
    void* context_ = nullptr;
    void* window_ = nullptr;
    void* previousWndProc_ = nullptr;
    bool graphicsReady_ = false;
    bool visible_ = true;
    bool cursorShown_ = false;
public:
    ModUI() = default;
    bool start(ll::io::Logger const& logger, CrackerEventQueue* finderEventQueue, UiEventQueue* uiEventQueue);
    void stop();

    void sendToUi(const UiEventHandler::Event& event) const;
    bool initialize(void* window, void* device, void* context);
    void shutdownGraphics();
    void invalidateDeviceObjects() const;
    void render(void* context, void* renderTarget);
    [[nodiscard]] bool graphicsReady() const;
    long long handleMessage(void* window, unsigned int message, unsigned long long wParam, long long lParam);
};
