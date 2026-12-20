//
// Created by imt96 on 20/12/2026.
//

#include "onEnable.h"
#include "ll/api/event/EventBus.h"
#include "ll/api/event/world/ClientLevelTickEvent.h"
#include "ChunkLoadedEvent.h"
#include "structure/StructureFinder.h"

namespace ev = ll::event;

namespace {
StructureFinder* activeFinder = nullptr;
}

void onEnable(const ll::mod::Mod& mod) {
    auto& logger = mod.getLogger();
    auto& bus = ev::EventBus::getInstance();

    static StructureFinder finder;
    activeFinder = &finder;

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
    if (activeFinder != nullptr) {
        activeFinder->shutdown();
        activeFinder = nullptr;
    }
}
