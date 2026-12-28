//
// Created by imt96 on 28/12/2026.
//

#include "SeedCracker.h"

#include "finder/ChunkLoadedEvent.h"
#include "finder/StructureFinder.h"
#include "ll/api/event/EventBus.h"
#include "ll/api/event/world/ClientLevelTickEvent.h"

SeedCracker::SeedCracker(ll::io::Logger& logger) : logger_(logger) {
}

SeedCracker::~SeedCracker() {
    onDisable();
}

void SeedCracker::onEnable() {
    if (enabled_) {
        return;
    }
    enabled_ = true;

    auto& bus = ll::event::EventBus::getInstance();

    if (!ui.start(logger_, &finderEventQueue, &uiEventQueue)) {
        logger_.error("failed to start the overlay");
    }
    finder.start(&logger_, &finderEventQueue, &uiEventQueue);

    chunkListener = bus.emplaceListener<ChunkLoadedEvent>(
        [this](ChunkLoadedEvent& e) {
            finder.inspectChunk(e);
        }
    );
}

void SeedCracker::onDisable() {
    if (!enabled_) {
        return;
    }
    enabled_ = false;

    auto& bus = ll::event::EventBus::getInstance();
    if (chunkListener) {
        bus.removeListener<ChunkLoadedEvent>(chunkListener);
        chunkListener.reset();
    }
    if (tickListener) {
        bus.removeListener<ll::event::ClientLevelTickEvent>(tickListener);
        tickListener.reset();
    }

    finder.shutdown();
    ui.stop();
}
