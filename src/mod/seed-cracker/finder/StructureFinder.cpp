//
// Created by imt96 on 20/12/2026.
//

#include "StructureFinder.h"
#include "structure/BuriedTreasure.h"
#include "structure/DesertTemple.h"
#include "structure/JungleTemple.h"
#include "structure/Outpost.h"
#include "structure/TrialChamber.h"
#include "structure/WitchHut.h"
#include "structure/Village.h"

namespace {
std::uint64_t chunkKey(ChunkPos const& pos, int dimension) {
    std::uint64_t const key = (static_cast<std::uint64_t>(static_cast<std::uint32_t>(pos.x)) << 32)
        | static_cast<std::uint32_t>(pos.z);
    return key ^ static_cast<std::uint64_t>(static_cast<std::uint32_t>(dimension) + 1u) * 0x9E3779B97F4A7C15ULL;
}
} // namespace

StructureFinder::~StructureFinder() {
    shutdown();
}

void StructureFinder::startUiHandler() {
    if (finderEventWorker.joinable()) {
        return;
    }
    finderEventWorker = std::thread([this] { uiHandlerLoop(); });
}

void StructureFinder::uiHandlerLoop() {
    while (true) {
        FinderEventHandler::Event ev;
        finderEventQueue_->wait_dequeue(ev);
        if (!ev) return;
        ev(*this);
    }
}

void StructureFinder::startWorker() {
    if (chunkWorker.joinable()) {
        return;
    }
    chunkWorker = std::thread([this] { workerLoop(); });
}

void StructureFinder::workerLoop() {
    while (true) {
        std::optional<ChunkSnapshot> snapshot;
        chunkQueue.wait_dequeue(snapshot);
        if (!snapshot.has_value()) {
            return;
        }
        scanSnapshot(*snapshot);
        chunksInQueue.fetch_sub(1, std::memory_order_relaxed);
    }
}

void StructureFinder::scanSnapshot(ChunkSnapshot const& snapshot) {
    std::shared_lock lock(rmu);
    for (const auto& finder : finders) {
        if (BlockPos found{}; finder->findStructureInChunkWhenEnabled(snapshot, found)) {
            logger_->info(
                "{} at {}, {}, {} (chunk {}, {})",
                finder->name(),
                found.x,
                found.y,
                found.z,
                snapshot.pos().x,
                snapshot.pos().z
            );
            uiEventQueue_->enqueue(UiEventHandler::handleNewFoundStructure(finder->name(), found.x, found.y, found.z));
        }
    }
}

void StructureFinder::inspectChunk(ChunkLoadedEvent& event) {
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
        logger_->warn(
            "skip chunk {}, {}: bad height range {}..{}",
            pos.x,
            pos.z,
            MCStructure::minY(event),
            MCStructure::maxY(event)
        );
        return;
    }

    chunkQueue.enqueue(ChunkSnapshot::capture(event));
    chunksInQueue.fetch_add(1, std::memory_order_relaxed);
    logger_->debug("enqueued chunk {}, {} (enqueued: {}; searched: {})", pos.x, pos.z, chunksInQueue.load(), searched.size());
}

void StructureFinder::shutdown() {
    if (chunkWorker.joinable()) {
        chunkQueue.enqueue(std::nullopt);
        chunkWorker.join();
    }
    if (finderEventWorker.joinable()) {
        finderEventQueue_->enqueue(nullptr);
        finderEventWorker.join();
    }
}

void StructureFinder::start(ll::io::Logger* logger, FinderEventQueue* finderEventQueue, UiEventQueue* uiEventQueue) {
    finderEventQueue_ = finderEventQueue;
    logger_ = logger;
    uiEventQueue_ = uiEventQueue;
    uiEventQueue->enqueue(UiEventHandler::handleHookDebugInfo(&chunksInQueue, &searchedChunks));
    {
        std::shared_lock lock(rmu);
        for (const auto& finder: finders) {
            uiEventQueue->enqueue(UiEventHandler::handleHookFinderDisabled(finder->name(), &finder->disabled));
        }
    }
    startWorker();
    startUiHandler();
    started = true;
}

StructureFinder::StructureFinder(): chunkQueue(1023) {
    registerStructureFinder(std::make_unique<Outpost>());
    registerStructureFinder(std::make_unique<DesertTemple>());
    registerStructureFinder(std::make_unique<JungleTemple>());
    registerStructureFinder(std::make_unique<WitchHut>());
    registerStructureFinder(std::make_unique<BuriedTreasure>());
    registerStructureFinder(std::make_unique<TrialChamber>());
    registerStructureFinder(std::make_unique<Village>());
}

void StructureFinder::registerStructureFinder(std::unique_ptr<MCStructure> s) {
    if (started) {
        return;
    }
    finders.emplace_back(std::move(s));
}