//
// Created by imt96 on 20/12/2026.
//

#pragma once
#include "../Shared.h"
#include "ChunkSnapshot.h"
#include "MCStructure.h"

#include <atomic>
#include <blockingconcurrentqueue.h>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <thread>
#include <utility>
#include <vector>


class StructureFinder {
    std::vector<std::unique_ptr<MCStructure>> finders;
    moodycamel::BlockingConcurrentQueue<std::optional<ChunkSnapshot>> structureFindQueue{1023};
    std::vector<StructureFound> foundStructuresSample;
    std::thread structureWorker;
    std::atomic<int> chunksInStructureQueue{0};

    std::shared_mutex chunkSampleRMu;
    std::atomic<bool> working{false};
    StructureFindings* sendFindings_ = nullptr;

    void workerLoop();
    void scanStructure(ChunkSnapshot const& snapshot);
    void registerStructureFinder(std::unique_ptr<MCStructure> s);
public:
    StructureFinder();
    ~StructureFinder() { stopWorker(); }
    [[nodiscard]] bool isWorking() const { return working.load(); }
    void startWorker(StructureFindings& sendFindings);
    void findInSnapshot(ChunkSnapshot snapshot);
    void stopWorker();
    [[nodiscard]] std::atomic<int>* chunksInQueueCounter() { return &chunksInStructureQueue; }
    [[nodiscard]] std::vector<std::pair<char const*, std::atomic<bool>*>> finderControls();
};
