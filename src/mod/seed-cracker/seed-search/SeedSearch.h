//
// Created by imt96 on 30/12/2026.
//

#pragma once
#include "Host.h"
#include "MC.h"
#include "SearchTypes.h"

#include <atomic>
#include <chrono>
#include <concepts>
#include <cstdint>
#include <format>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

template <typename T>
concept Logable = requires(T& logger) {
    logger.debug(std::format_string<>{""});
    logger.info(std::format_string<>{""});
    logger.warn(std::format_string<>{""});
    logger.error(std::format_string<>{""});
};

template <typename U>
concept SearchHandler = requires(U& handle) {
    handle.searchDone(false, uint64_t{0});
};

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
    using Opts = SearchOpts;

    struct LoggerSink {
        virtual ~LoggerSink() = default;
        virtual void debug(std::string const& line) = 0;
        virtual void info(std::string const& line) = 0;
        virtual void warn(std::string const& line) = 0;
        virtual void error(std::string const& line) = 0;

        template <typename... Args>
        void debug(std::format_string<Args...> fmt, Args&&... args) {
            debug(std::format(fmt, std::forward<Args>(args)...));
        }
        template <typename... Args>
        void info(std::format_string<Args...> fmt, Args&&... args) {
            info(std::format(fmt, std::forward<Args>(args)...));
        }
        template <typename... Args>
        void warn(std::format_string<Args...> fmt, Args&&... args) {
            warn(std::format(fmt, std::forward<Args>(args)...));
        }
        template <typename... Args>
        void error(std::format_string<Args...> fmt, Args&&... args) {
            error(std::format(fmt, std::forward<Args>(args)...));
        }
    };

    struct ResultSink {
        virtual ~ResultSink() = default;
        virtual void searchDone(bool foundSeed, uint64_t seed) = 0;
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
        std::unique_ptr<LoggerSink> logger;
        std::unique_ptr<ResultSink> handle;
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
    bool checkSamples();
public:
    template<Logable T, SearchHandler U>
    bool startSearch(Opts opts, T logger, U handle);

    SeedSearch() = default;
    ~SeedSearch();

    SeedSearch(SeedSearch const&) = delete;
    SeedSearch& operator=(SeedSearch const&) = delete;

    void interrupt();
    void wait();
    [[nodiscard]] bool isSearching() const;
    [[nodiscard]] static Opts defaultOpts();

    void insertL32Sample(const MC::Lower32BitSample& l32Sample);
    [[nodiscard]] bool isL32Ok() const;

    void insertJLcgSample(const MC::JavaLCGSample& jLcgSample);
    [[nodiscard]] bool isJLcgOk() const;

    void insertH32Sample(const MC::Upper32BitSample& h32Sample);
    [[nodiscard]] bool isH32Ok() const;

    [[nodiscard]] std::vector<Host::AvailableDevice> getAvailableDevices() const {
        return host_.getAvailableDevices();
    }
};

template<Logable T>
class SeedSearchLoggerSink final : public SeedSearch::LoggerSink {
    T inner_;
public:
    explicit SeedSearchLoggerSink(T logger) : inner_(std::move(logger)) {}
    void debug(std::string const& line) override { inner_.debug("{}", line); }
    void info(std::string const& line) override { inner_.info("{}", line); }
    void warn(std::string const& line) override { inner_.warn("{}", line); }
    void error(std::string const& line) override { inner_.error("{}", line); }
};

template<SearchHandler U>
class SeedSearchResultSink final : public SeedSearch::ResultSink {
    U inner_;
public:
    explicit SeedSearchResultSink(U handle) : inner_(std::move(handle)) {}
    void searchDone(bool foundSeed, uint64_t seed) override { inner_.searchDone(foundSeed, seed); }
};

template<Logable T, SearchHandler U>
bool SeedSearch::startSearch(Opts opts, T logger, U handle) {
    std::lock_guard lock(runMu);
    if (worker_.searchStarted.load()) {
        return false;
    }
    if (worker_.searchWorker.joinable()) {
        worker_.searchWorker.join();
    }
    worker_.interrupt.store(false);
    worker_.logger = std::make_unique<SeedSearchLoggerSink<T>>(std::move(logger));
    worker_.handle = std::make_unique<SeedSearchResultSink<U>>(std::move(handle));
    if (!checkSamples()) {
        worker_.handle->searchDone(false, 0);
        return false;
    }
    worker_.searchStarted.store(true);
    worker_.searchWorker = std::thread([this, opts] {
        startSearchWorker(opts);
    });
    return true;
}
