//
// Created by imt96 on 20/12/2026.
//

#pragma once
#include "BiomeSnapshot.h"
#include "ChunkSnapshot.h"
#include "FinderEventHandler.h"
#include "MCStructure.h"
#include "UiEventHandler.h"

#include "ll/api/io/Logger.h"
#include "mc/world/level/BlockPos.h"
#include "mc/world/level/ChunkPos.h"
#include "mc/world/level/dimension/Dimension.h"

#include <atomic>
#include <blockingconcurrentqueue.h>
#include <optional>
#include <unordered_map>
#include <parallel_hashmap/phmap.h>
#include <thread>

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
    friend class FinderEventHandler;
    struct Match {
        char const* name = "";
        BlockPos    pos;
        ChunkPos    chunk;
    };

    ll::io::Logger* logger_ = nullptr;

    phmap::flat_hash_set<std::uint64_t> searched{4095};

    std::vector<MC::Lower32BitSample> foundL32Sample;
    std::vector<MC::JavaLCGSample> foundJavaLCGSample;
    std::vector<MC::Upper32BitSample> foundBiomesSample;
    std::unordered_map<ChunkPos, std::tuple<MC::BiomeType, int>> cachedBiomes;

    std::vector<std::unique_ptr<MCStructure>> finders;

    std::atomic<int> chunksInQueue{0};
    std::atomic<int> cachedBiomeChunks{0};
    std::atomic<int> searchedChunks{0};

    moodycamel::BlockingConcurrentQueue<std::optional<ChunkSnapshot>> structureQueue;
    moodycamel::BlockingConcurrentQueue<std::optional<BiomeSnapshot>> biomeQueue;
    std::thread               structureWorker;
    std::thread               biomeWorker;

    FinderEventQueue* finderEventQueue_ = nullptr;
    UiEventQueue*     uiEventQueue_     = nullptr;
    std::thread       finderEventWorker;
    bool started = false;

    void startWorkers();
    void structureWorkerLoop();
    void biomeWorkerLoop();
    void scanSnapshot(ChunkSnapshot const& snapshot);
    void scanBiome(BiomeSnapshot const& snapshot);
    void startUiHandler();
    void uiHandlerLoop();
    bool trySampleChunkBiome(ChunkPos const& cpos, std::tuple<MC::BiomeType, int> const& btNy);
    void registerStructureFinder(std::unique_ptr<MCStructure> s);
public:
    StructureFinder();
    ~StructureFinder();

    void start(ll::io::Logger* logger, FinderEventQueue* finderEventQueue, UiEventQueue* uiEventQueue);
    StructureFinder(StructureFinder const&)            = delete;
    StructureFinder& operator=(StructureFinder const&) = delete;

    void inspectChunk(ChunkLoadedEvent& event);
    void shutdown();
};
