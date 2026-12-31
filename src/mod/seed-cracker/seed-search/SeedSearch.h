//
// Created by imt96 on 30/12/2026.
//

#pragma once
#include "Host.h"
#include "MC.h"
#include "kernel/High32.h"

#include <atomic>
#include <chrono>
#include <concepts>
#include <memory>
#include <mutex>
#include <string_view>
#include <thread>
#include <vector>

struct Logger {
    virtual ~Logger() = default;
    virtual void debug(const char* fmt, ...) { (void)fmt; }
    virtual void info(const char* fmt, ...) { (void)fmt; }
    virtual void warn(const char* fmt, ...) { (void)fmt; }
    virtual void error(const char* fmt, ...) { (void)fmt; }
};

struct HSearchResult {
    virtual ~HSearchResult() = default;
    virtual void searchDone(const bool foundSeed, uint64_t seed) {
        (void)foundSeed;
        (void)seed;
    }
};

template <typename T>
concept Logable = std::derived_from<T, Logger>;

template <typename U>
concept SearchHandler = std::derived_from<U, HSearchResult>;

enum class SearchStopReason {
    SeedSearchDoneSuccessfully,
    SeedSearchDoneFailed,
    SeedSearchInterrupted
};
constexpr std::string_view to_string(const SearchStopReason s) noexcept {
    switch (s) {
    case SearchStopReason::SeedSearchDoneSuccessfully: return "Seed is found.";
    case SearchStopReason::SeedSearchDoneFailed: return "Seed search is done with no unique seed found.";
    case SearchStopReason::SeedSearchInterrupted: return "Seed search is interrupted mid-run.";
    }
    return "Unknown";
}
class SeedSearch {
public:
    struct Opts {
        int deviceToUse = -1;
        uint64_t l32WorkSize = 1u << 26;
        size_t l32MaxMatches = 1u << 12;
        size_t h32ComputeThreads = High32::defaultComputeThreads();
        const int mc = MC_26_3;
        const bool large = false;
    };
private:
    template <typename T>
    struct SamplesCutOffInd {
        std::vector<T> samples;
        int cutOff = 0;
        bool isEnoughSamples = false;
    };

    struct SeedSearchWorker {
        std::thread searchWorker;
        std::atomic<bool> interrupt{false};
        std::atomic<bool> searchStarted{false};
        std::unique_ptr<Logger> logger;
        std::unique_ptr<HSearchResult> handle;
        std::chrono::steady_clock::time_point startTime{};
    };
    mutable std::mutex runMu;
    SamplesCutOffInd<MC::Lower32BitSample> l32Samples_;
    SamplesCutOffInd<MC::JavaLCGSample> jLcgSamples_;
    SamplesCutOffInd<MC::Upper32BitSample> u32Samples_;
    SeedSearchWorker worker_;
    Host host_;

    void startSearchWorker(Opts opts);
    void stopWorker(SearchStopReason reason, uint64_t seed = 0);
    bool interrupted();
    [[nodiscard]] bool samplesReady() const;
public:
    template<Logable T, SearchHandler U>
    void startSearch(Opts opts, T logger, U handle);

    SeedSearch() = default;
    ~SeedSearch();

    SeedSearch(SeedSearch const&) = delete;
    SeedSearch& operator=(SeedSearch const&) = delete;

    void interrupt();

    void insertL32Sample(const MC::Lower32BitSample& l32Sample);
    [[nodiscard]] bool isL32Ok() const;

    void insertJLcgSample(const MC::JavaLCGSample& jLcgSample);
    [[nodiscard]] bool isJLcgOk() const;

    void insertH32Sample(const MC::Upper32BitSample& h32Sample);
    [[nodiscard]] bool isH32Ok() const;
};

template<Logable T, SearchHandler U>
void SeedSearch::startSearch(Opts opts, T logger, U handle) {
    std::lock_guard lock(runMu);
    if (worker_.searchStarted.load()) {
        return;
    }
    if (worker_.searchWorker.joinable()) {
        worker_.searchWorker.join();
    }
    worker_.interrupt.store(false);
    worker_.logger = std::make_unique<T>(std::move(logger));
    worker_.handle = std::make_unique<U>(std::move(handle));
    if (!samplesReady()) {
        worker_.logger->warn("Not enough samples to start seed search.\n");
        worker_.handle->searchDone(false, 0);
        return;
    }
    worker_.searchStarted.store(true);
    worker_.searchWorker = std::thread([this, opts] {
        startSearchWorker(opts);
    });
}
