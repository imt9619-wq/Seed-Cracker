//
// Created by imt96 on 22/12/2026.
//

#pragma once
#include "../MC.h"
#include <generator.h>
#include <stop_token>
#include <thread>
#include <optional>
#include <semaphore>
#include <memory>
#include <utility>
#include <vector>
#include <blockingconcurrentqueue.h>

struct Worker {
    int seedMin_;
    int seedMax_;
    int mc;
    int dim;
    Generator gen{};
    std::vector<MC::Upper32BitSample> m_want;
    moodycamel::BlockingConcurrentQueue<std::optional<std::tuple<uint32_t, uint16_t>>> l48s;
    std::vector<uint16_t> cpy_top_to;
    std::binary_semaphore done_{0};
    std::jthread thread;

    Worker(
        int seedMin,
        int seedMax,
        std::vector<MC::Upper32BitSample> want,
        int mc,
        int large,
        int dim = DIM_OVERWORLD
    );
    ~Worker();
    Worker(const Worker&) = delete;
    Worker& operator=(const Worker&) = delete;

    void run(const std::stop_token& stoken);
    void searchTop16(uint32_t low32, uint16_t mid16, const std::stop_token& stoken);
    void submit(uint32_t low32, uint16_t mid16);
    void wait();
};

class High32 {
    std::vector<MC::Upper32BitSample> m_want;
    int m_large = 0;
    int m_mc = MC_26_3;
    size_t computeThreads_ = 1;
    mutable std::vector<std::unique_ptr<Worker>> workers_;
public:
    static size_t defaultComputeThreads() { return std::thread::hardware_concurrency(); }
    explicit High32(
        std::vector<MC::Upper32BitSample> want_match,
        int large_biomes = 0,
        size_t computeThreads = 0,
        int mc = MC_26_3
    );
    ~High32() = default;
    High32(const High32&) = delete;
    High32& operator=(const High32&) = delete;
    size_t threadsSize() const { return computeThreads_; }

    void searchTop16(uint32_t low32, uint16_t mid16, std::vector<uint16_t>& cpy_top_to) const;
};
