//
// Created by imt96 on 20/12/2026.
//

#include "StructureFinder.h"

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

void StructureFinder::startWorker() {
    if (worker.joinable()) {
        return;
    }
    stopping = false;
    worker = std::thread([this] { workerLoop(); });
}

void StructureFinder::workerLoop() {
    while (true) {
        ChunkSnapshot snapshot;
        {
            std::unique_lock lock(mutex);
            cv.wait(lock, [this] { return stopping || !jobs.empty(); });
            if (stopping && jobs.empty()) {
                return;
            }
            snapshot = std::move(jobs.front());
            jobs.pop_front();
        }
        scanSnapshot(snapshot);
    }
}

void StructureFinder::scanSnapshot(ChunkSnapshot const& snapshot) {
    MCStructure* finders[] = {&outpost, &desertTemple, &jungleTemple, &witchHut, &buriedTreasure, &trialChamber};
    for (MCStructure* finder : finders) {
        BlockPos found{};
        while (finder->findStructureInChunk(snapshot, found)) {
            std::lock_guard lock(mutex);
            results.push_back(Match{finder->name(), found, snapshot.pos()});
            if (finder != &trialChamber) {
                break;
            }
        }
    }
}

void StructureFinder::inspectChunk(ChunkLoadedEvent& event, ll::io::Logger const& logger) {
    ChunkPos const pos = event.pos();
    int const dimension = event.dimension().getDimensionId();
    if (dimension != 0) {
        return;
    }
    if (!searched.insert(chunkKey(pos, dimension)).second) {
        return;
    }

    if (!MCStructure::heightRangeOk(event)) {
        logger.warn(
            "skip chunk {}, {}: bad height range {}..{}",
            pos.x,
            pos.z,
            MCStructure::minY(event),
            MCStructure::maxY(event)
        );
        return;
    }

    startWorker();
    {
        ChunkSnapshot   snapshot = ChunkSnapshot::capture(event);
        std::lock_guard lock(mutex);
        jobs.push_back(std::move(snapshot));
    }
    cv.notify_one();
}

void StructureFinder::flushResults(ll::io::Logger const& logger) {
    std::deque<Match> ready;
    {
        std::lock_guard lock(mutex);
        ready.swap(results);
    }

    for (Match const& match : ready) {
        logger.info(
            "{} at {}, {}, {} (chunk {}, {})",
            match.name,
            match.pos.x,
            match.pos.y,
            match.pos.z,
            match.chunk.x,
            match.chunk.z
        );
    }
}

void StructureFinder::shutdown() {
    {
        std::lock_guard lock(mutex);
        stopping = true;
    }
    cv.notify_one();
    if (worker.joinable()) {
        worker.join();
    }
}
