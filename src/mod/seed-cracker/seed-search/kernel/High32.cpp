//
// Created by imt96 on 22/12/2026.
//

#include "High32.h"

#include "biomes.h"
#include "generator.h"

#include <algorithm>
#include <stdexcept>

Worker::Worker(
    const int seedMin,
    const int seedMax,
    std::vector<MC::Upper32BitSample> want,
    const int mc,
    const int large,
    const int dim
)
    : seedMin_(seedMin),
      seedMax_(seedMax),
      mc(mc),
      dim(dim),
      m_want(std::move(want))
{
    setupGenerator(&gen, mc, large ? LARGE_BIOMES : 0);
    thread = std::jthread([this](const std::stop_token& stoken) {
        run(stoken);
    });
}

Worker::~Worker() {
    if (thread.joinable()) {
        thread.request_stop();
        l48s.enqueue(std::nullopt);
        thread.join();
    }
}

void Worker::run(const std::stop_token& stoken) {
    while (!stoken.stop_requested()) {
        std::optional<std::tuple<uint32_t, uint16_t>> optL48;
        l48s.wait_dequeue(optL48);
        if (!optL48.has_value()) {
            return;
        }
        const auto [low32, mid16] = optL48.value();
        searchTop16(low32, mid16, stoken);
        done_.release();
    }
}

void Worker::searchTop16(const uint32_t low32, const uint16_t mid16, const std::stop_token& stoken) {
    cpy_top_to.clear();
    for (uint32_t top = static_cast<uint32_t>(seedMin_); top < static_cast<uint32_t>(seedMax_); ++top) {
        if (stoken.stop_requested())
            return;
        const uint64_t seed = (static_cast<uint64_t>(top) << 48)
            | (static_cast<uint64_t>(mid16) << 32)
            | low32;
        applySeed(&gen, dim, seed);
        bool matched = true;
        for (const auto& sample : m_want) {
            const auto& [x, y, z] = std::get<0>(sample);
            if (getBiomeAt(&gen, 1, x, y, z) != static_cast<int>(std::get<1>(sample))) {
                matched = false;
                break;
            }
        }
        if (matched)
            cpy_top_to.push_back(static_cast<uint16_t>(top));
    }
}

void Worker::submit(const uint32_t low32, const uint16_t mid16) {
    l48s.enqueue(std::tuple{low32, mid16});
}

void Worker::wait() {
    done_.acquire();
}

High32::High32(std::vector<MC::Upper32BitSample> want_match, const int large_biomes, size_t computeThreads)
    : m_want(std::move(want_match)), m_large(large_biomes ? 1 : 0), computeThreads_(computeThreads) {
    if (m_want.empty()) {
        throw std::runtime_error("use at least one biome sample");
    }
    if (computeThreads_ == 0)
        computeThreads_ = std::thread::hardware_concurrency();
    if (computeThreads_ == 0)
        computeThreads_ = 1;
    if (computeThreads_ > 65536)
        computeThreads_ = 65536;

    workers_.reserve(computeThreads_);
    for (size_t i = 0; i < computeThreads_; ++i) {
        const int lo = static_cast<int>(i * 65536 / computeThreads_);
        const int hi = static_cast<int>((i + 1) * 65536 / computeThreads_);
        workers_.push_back(std::make_unique<Worker>(lo, hi, m_want, MC_26_3, m_large));
    }
}

High32::~High32() = default;

bool High32::matchesSeed(const uint64_t seed) const {
    Generator gen{};
    setupGenerator(&gen, MC_26_3, m_large ? LARGE_BIOMES : 0);
    applySeed(&gen, DIM_OVERWORLD, seed);
    for (const auto& sample : m_want) {
        const auto& [x, y, z] = std::get<0>(sample);
        if (getBiomeAt(&gen, 1, x, y, z) != static_cast<int>(std::get<1>(sample)))
            return false;
    }
    return true;
}

void High32::searchTop16(const uint32_t low32, const uint16_t mid16, std::vector<uint16_t>& cpy_top_to) const {
    cpy_top_to.clear();
    for (const auto& worker : workers_)
        worker->submit(low32, mid16);
    for (const auto& worker : workers_) {
        worker->wait();
        cpy_top_to.insert(cpy_top_to.end(), worker->cpy_top_to.begin(), worker->cpy_top_to.end());
    }
    std::ranges::sort(cpy_top_to);
}
