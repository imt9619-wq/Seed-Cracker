//
// Created by imt96 on 28/12/2026.
//

#include "SeedCracker.h"

#include "finder/ChunkLoadedEvent.h"
#include "finder/MCStructure.h"
#include "ll/api/event/EventBus.h"
#include "mc/world/level/dimension/Dimension.h"

#include <cstdarg>

namespace {
std::uint64_t chunkKey(ChunkPos const& pos, const int dimension) {
    std::uint64_t const key = (static_cast<std::uint64_t>(static_cast<std::uint32_t>(pos.x)) << 32)
        | static_cast<std::uint32_t>(pos.z);
    return key ^ static_cast<std::uint64_t>(static_cast<std::uint32_t>(dimension) + 1u) * 0x9E3779B97F4A7C15ULL;
}
} // namespace


void SeedCracker::onEnable() {
    if (enabled_) {
        return;
    }
    enabled_ = true;
    searched.clear();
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
    sendLine(UiLogLevel::Info, "Hi");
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

void SeedCracker::handleStructureFound(StructureFound const& found) const {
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
}

void SeedCracker::handleBiomeFound(BiomeFound const& found) const {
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
    if (!searched.insert(chunkKey(pos, dimension)).second) {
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
    sFinder.findInSnapshot(ChunkSnapshot::capture(event));
    bFinder.findInSnapshot(BiomeSnapshot::capture(event));
}

void SeedCracker::onDisable() {
    shutdown();
}

SeedCracker::~SeedCracker() {
    onDisable();
}

void SeedCracker::sendLine(const UiLogLevel lvl, char const* fmt, ...) {
    char buf[512];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    uiEvents_.enqueue(UiEventHandler::handleLogging(std::string(buf), lvl));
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

    sFinder.stopWorker();
    bFinder.stopWorker();
    stopSeedCrackerTransactions();
    ui.stop();

    UiEventHandler::Event leftover;
    while (uiEvents_.try_dequeue(leftover)) {
    }
}
