//
// Created by imt96 on 31/12/2026.
//

#include "seed-search/SeedSearch.h"

#include "kernel/High32.h"
#include "kernel/JavaLCG.h"
#include "kernel/MT19937.h"

#include <algorithm>
#include <cmath>
#include <exception>
#include <utility>

namespace {
constexpr int ExtraFilterBits = 12;
constexpr uint64_t Lower32RequiredOdds = 1ULL << (32 + ExtraFilterBits);
constexpr uint64_t Mid16RequiredOdds = 1ULL << (16 + ExtraFilterBits);
constexpr uint64_t Upper32RequiredOdds = 1ULL << 34;

bool L48SampleRarityLess(
    const MC::STParams& aParams, const int aSpacing,
    const MC::STParams& bParams, const int bSpacing) {
    return (aParams.c_spacing - aParams.c_sep) / (aSpacing + 1)
        < (bParams.c_spacing - bParams.c_sep) / (bSpacing + 1);
}

template <typename Sample>
bool containsSample(std::vector<Sample> const& samples, Sample const& sample) {
    for (Sample const& existing : samples) {
        if (existing == sample) {
            return true;
        }
    }
    return false;
}

template <typename Sample>
void insertL48SampleInRarityOrdering(Sample const& insert, std::vector<Sample>& insertTo) {
    if (containsSample(insertTo, insert)) {
        return;
    }
    auto const pos = std::upper_bound(
        insertTo.begin(),
        insertTo.end(),
        insert,
        [](Sample const& a, Sample const& b) {
            return L48SampleRarityLess(
                MC::toSTParams(a.type), a.chunkWithin,
                MC::toSTParams(b.type), b.chunkWithin
            );
        }
    );
    insertTo.insert(pos, insert);
}

template <typename Sample>
bool isEnoughL48Samples(std::vector<Sample> const& samples, const uint64_t startSearchCombinationMin, int& enoughAt) {
    uint64_t leftWithCombinations = startSearchCombinationMin;
    enoughAt = 0;
    for (int i = 0; i < static_cast<int>(samples.size()); i++) {
        const Sample& sample = samples[i];
        const MC::STParams params = MC::toSTParams(sample.type);
        const int toleranceSpread = std::max(1, MC::sq(sample.chunkWithin));
        const int sampleOdd = MC::floor_div(params.paramsOdd(), toleranceSpread);
        if (sampleOdd <= 1) {
            continue;
        }
        leftWithCombinations /= static_cast<uint64_t>(sampleOdd);
        if (leftWithCombinations == 0) {
            enoughAt = i + 1;
            return true;
        }
    }
    return false;
}

uint64_t biomeApproximateOdds(const MC::BiomeType biome) {
    const int rank = std::clamp(MC::biomeRarityRank(biome), 0, 4);
    const double odds = (1.0 / 0.42) * std::pow(4.5, static_cast<double>(4 - rank));
    return std::max<uint64_t>(2, static_cast<uint64_t>(odds));
}

bool isEnoughH32Samples(const std::vector<MC::Upper32BitSample>& samples, int& enoughAt) {
    uint64_t leftWithCombinations = Upper32RequiredOdds;
    enoughAt = 0;
    for (int i = 0; i < static_cast<int>(samples.size()); i++) {
        const auto sampleOdd = biomeApproximateOdds(samples[i].biome);
        if (sampleOdd <= 1) {
            continue;
        }
        leftWithCombinations /= sampleOdd;
        if (leftWithCombinations == 0) {
            enoughAt = i + 1;
            return true;
        }
    }
    return false;
}

template <typename Sample>
std::vector<Sample> samplesForSearch(std::vector<Sample> const& samples, int cutOff) {
    if (cutOff <= 0 || cutOff >= static_cast<int>(samples.size())) {
        return samples;
    }
    return {samples.begin(), samples.begin() + cutOff};
}

} // namespace

SeedSearch::~SeedSearch() {
    interrupt();
    wait();
}

void SeedSearch::interrupt() {
    worker_.interrupt.store(true);
}

void SeedSearch::wait() {
    if (worker_.searchWorker.joinable()) {
        worker_.searchWorker.join();
    }
}

bool SeedSearch::isSearching() const {
    return worker_.searchStarted.load();
}

SearchOpts SeedSearch::defaultOpts() {
    SearchOpts opts;
    opts.mc = MC_26_3;
    return opts;
}

bool SeedSearch::checkSamples() {
    if (!l32Samples_.isEnoughSamples) {
        worker_.logger->warn("Not enough Lower 32 bit Structure samples to start seed search.");
        return false;
    }
    if (!jLcgSamples_.isEnoughSamples) {
        worker_.logger->warn("Not enough Java LCG Structure samples to start seed search.");
        return false;
    }
    if (!u32Samples_.isEnoughSamples) {
        worker_.logger->warn("Not enough Upper 32 bit Biome samples to start seed search.");
        return false;
    }
    return true;
}

bool SeedSearch::isL32Ok() const {
    std::lock_guard lock(runMu);
    return l32Samples_.isEnoughSamples;
}

bool SeedSearch::isJLcgOk() const {
    std::lock_guard lock(runMu);
    return jLcgSamples_.isEnoughSamples;
}

bool SeedSearch::isH32Ok() const {
    std::lock_guard lock(runMu);
    return u32Samples_.isEnoughSamples;
}

void SeedSearch::insertL32Sample(const MC::Lower32BitSample& l32Sample) {
    std::lock_guard lock(runMu);
    insertL48SampleInRarityOrdering(l32Sample, l32Samples_.samples);
    l32Samples_.isEnoughSamples = isEnoughL48Samples(l32Samples_.samples, Lower32RequiredOdds, l32Samples_.cutOff);
}

void SeedSearch::insertJLcgSample(const MC::JavaLCGSample& jLcgSample) {
    std::lock_guard lock(runMu);
    insertL48SampleInRarityOrdering(jLcgSample, jLcgSamples_.samples);
    jLcgSamples_.isEnoughSamples = isEnoughL48Samples(jLcgSamples_.samples, Mid16RequiredOdds, jLcgSamples_.cutOff);
}

void SeedSearch::insertH32Sample(const MC::Upper32BitSample& h32Sample) {
    std::lock_guard lock(runMu);
    if (containsSample(u32Samples_.samples, h32Sample)) {
        return;
    }
    auto const pos = std::ranges::upper_bound(
        u32Samples_.samples,
        h32Sample,
        [](MC::Upper32BitSample const& a, MC::Upper32BitSample const& b) {
            return MC::biomeRarityRank(a.biome) < MC::biomeRarityRank(b.biome);
        }
    );
    u32Samples_.samples.insert(pos, h32Sample);
    u32Samples_.isEnoughSamples = isEnoughH32Samples(u32Samples_.samples, u32Samples_.cutOff);
}

void SeedSearch::startSearchWorker(Opts opts) {
    std::vector<MC::Lower32BitSample> l32Samples;
    std::vector<MC::JavaLCGSample> jLcgSamples;
    std::vector<MC::Upper32BitSample> u32Samples;
    {
        std::lock_guard lock(runMu);
        l32Samples = samplesForSearch(l32Samples_.samples, l32Samples_.cutOff);
        jLcgSamples = samplesForSearch(jLcgSamples_.samples, jLcgSamples_.cutOff);
        u32Samples = samplesForSearch(u32Samples_.samples, u32Samples_.cutOff);
        worker_.startTime = std::chrono::steady_clock::now();
    }

    try {
        if (opts.mc == 0) {
            opts.mc = MC_26_3;
        }
        host_.setDevice(opts.deviceToUse);

        const size_t workSize = opts.l32WorkSize == 0 ? 1u << 26 : static_cast<size_t>(opts.l32WorkSize);
        MT19937 mt(host_, l32Samples, opts.l32MaxMatches);
        JavaLCG lcg(std::move(jLcgSamples));
        High32 high(std::move(u32Samples), opts.large ? 1 : 0, opts.h32ComputeThreads, opts.mc);

        std::vector<uint32_t> lower_matches;
        const auto lower_start = worker_.startTime;
        for (uint64_t off = 0; off < 0x100000000ULL; off += workSize) {
            std::vector<uint32_t> matches;
            mt.tryMatchFromOffset(static_cast<uint32_t>(off), matches, workSize);
            lower_matches.insert(lower_matches.end(), matches.begin(), matches.end());
            if (interrupted()) {
                return;
            }
        }
        const auto lower_end = std::chrono::steady_clock::now();
        const auto lower_duration = std::chrono::duration_cast<std::chrono::seconds>(lower_end - lower_start);
        worker_.logger->info(
            "Lower 32 finished; Found {} matches; ({} s)",
            lower_matches.size(),
            lower_duration.count()
        );

        std::vector<std::pair<uint32_t, uint16_t>> mid_matches;
        const auto mid_start = std::chrono::steady_clock::now();
        for (uint32_t low : lower_matches) {
            std::vector<uint16_t> mids;
            lcg.searchMid16(low, mids);
            for (uint16_t mid : mids)
                mid_matches.emplace_back(low, mid);
            if (interrupted()) {
                return;
            }
        }
        const auto mid_end = std::chrono::steady_clock::now();
        const auto mid_duration = std::chrono::duration_cast<std::chrono::milliseconds>(mid_end - mid_start);
        worker_.logger->info(
            "Mid 16 finished; Found {} matches; ({} ms)",
            mid_matches.size(),
            mid_duration.count()
        );

        std::vector<uint64_t> seeds;
        const auto upper_start = std::chrono::steady_clock::now();
        for (const auto& [low, mid] : mid_matches) {
            std::vector<uint16_t> tops;
            high.searchTop16(low, mid, tops);
            for (uint16_t top : tops) {
                seeds.push_back((static_cast<uint64_t>(top) << 48)
                    | (static_cast<uint64_t>(mid) << 32)
                    | low);
            }
            if (interrupted()) {
                return;
            }
        }
        const auto upper_end = std::chrono::steady_clock::now();
        const auto upper_duration = std::chrono::duration_cast<std::chrono::seconds>(upper_end - upper_start);
        worker_.logger->info(
            "Upper 32 finished ({} threads); Found {} matches; ({} s)",
            high.threadsSize(),
            seeds.size(),
            upper_duration.count()
        );

        worker_.logger->info("Found {} matches.", seeds.size());
        if (seeds.size() == 1) {
            stopWorker(SearchStopReason::SeedSearchDoneSuccessfully, seeds[0]);
            return;
        }
        stopWorker(SearchStopReason::SeedSearchDoneFailed);
    } catch (std::exception const& e) {
        worker_.logger->error("Seed search failed: {}", e.what());
        stopWorker(SearchStopReason::SeedSearchDoneFailed);
    }
}

void SeedSearch::stopWorker(const SearchStopReason reason, const uint64_t seed)
{
    const auto end = std::chrono::steady_clock::now();
    const auto duration = std::chrono::duration_cast<std::chrono::seconds>(end - worker_.startTime);
    worker_.logger->info(
        "Seed search finished (Reason: {}); Elapsed time: {}s",
        to_string(reason),
        duration.count()
    );
    if (reason == SearchStopReason::SeedSearchDoneSuccessfully) {
        worker_.logger->info("Found seed: {}", static_cast<int64_t>(seed));
        worker_.handle->searchDone(true, seed);
    } else {
        if (reason == SearchStopReason::SeedSearchDoneFailed) {
            worker_.logger->info("Failed to find a unique seed.");
        }
        worker_.handle->searchDone(false, 0);
    }
    worker_.searchStarted.store(false);
}

bool SeedSearch::interrupted() {
    if (!worker_.interrupt.load()) {
        return false;
    }
    stopWorker(SearchStopReason::SeedSearchInterrupted);
    return true;
}
