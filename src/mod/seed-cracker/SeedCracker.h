//
// Created by imt96 on 28/12/2026.
//

#pragma once

#include "FinderEventHandler.h"
#include "UiEventHandler.h"
#include "finder/StructureFinder.h"
#include "ll/api/event/ListenerBase.h"
#include "ui/ModUI.h"

class SeedCracker {
    // The queues are declared first so they outlive ui and finder.
    ll::io::Logger&  logger_;
    FinderEventQueue finderEventQueue{127};
    UiEventQueue     uiEventQueue{127};
    ModUI            ui;
    StructureFinder  finder;

    ll::event::ListenerPtr chunkListener;
    ll::event::ListenerPtr tickListener;
    bool                   enabled_ = false;

public:
    explicit SeedCracker(ll::io::Logger& logger);
    ~SeedCracker();

    SeedCracker(SeedCracker const&)            = delete;
    SeedCracker& operator=(SeedCracker const&) = delete;

    void onEnable();
    void onDisable();
};
