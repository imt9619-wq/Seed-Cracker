//
// Created by imt96 on 20/12/2026.
//

#include "onEnable.h"
#include "finder/ChunkLoadedEvent.h"
#include "ll/api/event/EventBus.h"
#include "ll/api/event/world/ClientLevelTickEvent.h"
#include "finder/structure/StructureFinder.h"
#include "ui/ModUI.h"

namespace ev = ll::event;

namespace {
StructureFinder* activeFinder = nullptr;
ModUI* activeUi = nullptr;
}

void onEnable(const ll::mod::Mod& mod) {
    auto& logger = mod.getLogger();
    auto& bus = ev::EventBus::getInstance();

    static StructureFinder finder;
    static ModUI ui;
    activeFinder = &finder;
    activeUi = &ui;
    ui.start(logger);

    bus.emplaceListener<ChunkLoadedEvent>(
        [&logger](ChunkLoadedEvent& e) {
            finder.inspectChunk(e, logger);
        }
    );

    bus.emplaceListener<ev::world::ClientLevelTickEvent>(
        [&logger](ev::world::ClientLevelTickEvent&) {
            finder.flushResults(logger);
        }
    );
}

void onDisable() {
    if (activeUi != nullptr) {
        activeUi->stop();
        activeUi = nullptr;
    }
    if (activeFinder != nullptr) {
        activeFinder->shutdown();
        activeFinder = nullptr;
    }
}
