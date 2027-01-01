//
// Created by imt96 on 30/12/2026.
//

#pragma once
#include "../Shared.h"
#include "BiomeSnapshot.h"

#include "mc/world/level/ChunkPos.h"

#include <atomic>
#include <blockingconcurrentqueue.h>
#include <optional>
#include <parallel_hashmap/phmap.h>
#include <shared_mutex>
#include <thread>
#include <unordered_map>

class BiomeFinder {
    moodycamel::BlockingConcurrentQueue<std::optional<BiomeSnapshot>> biomeFindQueue{1023};
    std::vector<MC::Upper32BitSample> foundBiomesSample;
    std::thread biomeWorker;

    std::unordered_map<ChunkPos, std::tuple<MC::BiomeType, int>> cachedBiomes;
    std::atomic<int> cachedBiomeChunks{0};
    std::atomic<int> chunksInBiomeQueue{0};

    std::shared_mutex biomeSampleRMu;

    std::atomic<bool> working{false};
    BiomeFindings* sendFindings_ = nullptr;
    phmap::flat_hash_set<std::uint64_t> searched{4095};

    void workerLoop();
    void scanBiome(BiomeSnapshot const& snapshot);
    bool trySampleChunkBiome(ChunkPos const& cpos, std::tuple<MC::BiomeType, int> const& btNy, BiomeFound& found);
public:
    BiomeFinder() = default;
    ~BiomeFinder(){ stopWorker(); }
    [[nodiscard]] bool isWorking() const { return working.load(); }
    void startWorker(BiomeFindings& sendFindings);
    void handleEvent(ChunkLoadedEvent ev);
    void stopWorker();
    [[nodiscard]] std::atomic<int>* chunksInQueueCounter() { return &chunksInBiomeQueue; }
    [[nodiscard]] std::atomic<int>* cachedBiomeChunksCounter() { return &cachedBiomeChunks; }
};

