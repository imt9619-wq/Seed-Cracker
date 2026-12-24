//
// Created by imt96 on 20/12/2026.
//

#pragma once
#include "BuriedTreasure.h"
#include "ChunkSnapshot.h"
#include "DesertTemple.h"
#include "JungleTemple.h"
#include "MCStructure.h"
#include "Outpost.h"
#include "TrialChamber.h"
#include "WitchHut.h"

#include "ll/api/io/Logger.h"
#include "mc/world/level/ChunkPos.h"
#include "mc/world/level/BlockPos.h"
#include "mc/world/level/dimension/Dimension.h"

#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>
#include <unordered_set>

struct LevelChunkPos{
    ChunkPos cpos;
    DimensionType dt;
    MCStructure& matched;
    bool operator==(const LevelChunkPos& other) const {
        return this->cpos==other.cpos && this->dt==other.dt;
    }
};

template <>
struct std::hash<LevelChunkPos> {
    size_t operator()(LevelChunkPos const& pos) const noexcept {
        return ll::hash_utils::HashCombiner{}
            .add(std::hash<ChunkPos>{}(pos.cpos))
            .add(std::hash<DimensionType>{}(pos.dt));
    }
}; // namespace std

class StructureFinder {
    struct Match {
        char const* name;
        BlockPos    pos;
        ChunkPos    chunk;
    };

    std::unordered_set<std::uint64_t> searched;
    Outpost                           outpost;
    DesertTemple                      desertTemple;
    JungleTemple                      jungleTemple;
    WitchHut                          witchHut;
    BuriedTreasure                    buriedTreasure;
    TrialChamber                      trialChamber;

    std::mutex              mutex;
    std::condition_variable cv;
    std::deque<ChunkSnapshot> jobs;
    std::deque<Match>         results;
    std::thread               worker;
    bool                      stopping = false;

    void startWorker();
    void workerLoop();
    void scanSnapshot(ChunkSnapshot const& snapshot);

public:
    StructureFinder() = default;
    ~StructureFinder();

    StructureFinder(StructureFinder const&)            = delete;
    StructureFinder& operator=(StructureFinder const&) = delete;

    void inspectChunk(ChunkLoadedEvent& event, ll::io::Logger const& logger);
    void flushResults(ll::io::Logger const& logger);
    void shutdown();
};
