//
// Created by imt96 on 28/12/2026.
//

#include "SeedCracker.h"

#include "finder/ChunkLoadedEvent.h"
#include "finder/MCStructure.h"
#include "ll/api/event/EventBus.h"
#include "mc/world/level/dimension/Dimension.h"

#include <variant>

void SeedCracker::onEnable() {
    if (enabled_) {
        return;
    }
    enabled_ = true;
    searchedChunks.store(0, std::memory_order_relaxed);

    auto& bus = ll::event::EventBus::getInstance();

    if (!ui.start(logger_, &crackerEventQueue, &uiEvents_)) {
        logger_.error("failed to start the overlay");
    }
    startSeedCrackerTransactions();
    sFinder.startWorker(sFindings_);
    bFinder.startWorker(bFindings_);

    ui.sendToUi(UiEventHandler::handleHookDebugInfo(
        sFinder.chunksInQueueCounter(),
        bFinder.chunksInQueueCounter(),
        &searchedChunks,
        bFinder.cachedBiomeChunksCounter()
    ));
    for (auto const& [name, disabled] : sFinder.finderControls()) {
        ui.sendToUi(UiEventHandler::handleHookFinderDisabled(name, disabled));
    }
    ui.sendToUi(UiEventHandler::handleDefaultOpts(SeedSearch::defaultOpts(), searcher_.getAvailableDevices()));
    uiLogger.info("Seed cracker enabled.");
    chunkListener = bus.emplaceListener<ChunkLoadedEvent>(
        [this](ChunkLoadedEvent& e) {
            inspectChunk(e);
        }
    );
}

void SeedCracker::startSeedCrackerTransactions() {
    if (bool expectTransactionStopped = true;
        transactionStopped.compare_exchange_strong(expectTransactionStopped, false)) {
        seedCrackerTransaction = std::thread([this]{ seedCrackerTransactionsLoop(); });
    }
}

void SeedCracker::drainFindings() {
    while (true) {
        bool handled = false;
        if (StructureFound found; sFindings_.try_dequeue(found)) {
            handleStructureFound(found);
            handled = true;
        }
        if (BiomeFound found; bFindings_.try_dequeue(found)) {
            handleBiomeFound(found);
            handled = true;
        }
        if (CrackerEventHandler::Event event; crackerEventQueue.try_dequeue(event)) {
            if (event) {
                event(*this);
            }
            handled = true;
        }
        if (!handled) {
            return;
        }
    }
}

void SeedCracker::handleStructureFound(StructureFound const& found){
    MC::BlockPos const& pos = structureFoundPos(found);
    std::string const& name = structureFoundName(found);
    ui.sendToUi(UiEventHandler::handleNewFoundStructure(name, pos.x, pos.y, pos.z));
    logger_.info(
        "Found Structure {} at {}, {}, {} (chunk {}, {})",
        name,
        pos.x,
        pos.y,
        pos.z,
        MC::floor_div(pos.x, 16),
        MC::floor_div(pos.z, 16)
    );
    if (const auto* jLcg = std::get_if<MC::JavaLCGSample>(&found)) {
        searcher_.insertJLcgSample(*jLcg);
    } else if (const auto* l32 = std::get_if<MC::Lower32BitSample>(&found)) {
        searcher_.insertL32Sample(*l32);
    }
}

void SeedCracker::handleBiomeFound(BiomeFound const& found) {
    ui.sendToUi(UiEventHandler::handleNewFoundBiome(
        MC::BiomeTypeFromName.nameOf(found.biome),
        found.pos.x,
        found.pos.y,
        found.pos.z
    ));
    logger_.info(
        "Found Biome {} at {}, {}, {} (chunk {}, {})",
        MC::BiomeTypeFromName.nameOf(found.biome),
        found.pos.x,
        found.pos.y,
        found.pos.z,
        MC::floor_div(found.pos.x, 16),
        MC::floor_div(found.pos.z, 16)
    );
    searcher_.insertH32Sample(found);
}

void SeedCracker::seedCrackerTransactionsLoop() {
    while (true) {
        wake_.wait();
        drainFindings();
        if (transactionStopped.load()) {
            drainFindings();
            return;
        }
    }
}

void SeedCracker::stopSeedCrackerTransactions() {
    transactionStopped.store(true);
    wake_.signal();
    if (seedCrackerTransaction.joinable()) {
        seedCrackerTransaction.join();
    }
}

void SeedCracker::inspectChunk(ChunkLoadedEvent& event) {
    ChunkPos const pos = event.pos();
    int const dimension = event.dimension().getDimensionId();
    if (dimension != 0) {
        return;
    }
    searchedChunks.fetch_add(1, std::memory_order_relaxed);
    if (!MCStructure::heightRangeOk(event)) {
        logger_.warn(
            "skip chunk {}, {}: bad height range {}..{}",
            pos.x,
            pos.z,
            MCStructure::minY(event),
            MCStructure::maxY(event)
        );
        return;
    }
    sFinder.handleEvent(event);
    bFinder.handleEvent(event);
}

void SeedCracker::onDisable() {
    shutdown();
}

SeedCracker::~SeedCracker() {
    onDisable();
}

void SeedCracker::shutdown() {
    logger_.info("SeedCracker is shutting down...");
    if (!enabled_) {
        return;
    }
    enabled_ = false;

    auto& bus = ll::event::EventBus::getInstance();
    if (chunkListener) {
        bus.removeListener<ChunkLoadedEvent>(chunkListener);
        chunkListener.reset();
    }

    searcher_.interrupt();
    searcher_.wait();
    sFinder.stopWorker();
    bFinder.stopWorker();
    stopSeedCrackerTransactions();
    ui.stop();

    UiEventHandler::Event leftover;
    while (uiEvents_.try_dequeue(leftover)) {
    }
}
