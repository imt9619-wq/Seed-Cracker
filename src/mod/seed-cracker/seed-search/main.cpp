#include <iostream>
#include "Host.h"
#include "kernel/MT19937.h"
#include "kernel/JavaLCG.h"
#include "kernel/High32.h"
#include <chrono>

constexpr size_t MAX_MATCHES = 4096;
constexpr size_t WORK_SIZE = 1ull << 26;
constexpr int LARGE_BIOMES_WORLD = 0;

int main() {
    std::cout << "\n";
    Host host{};
    std::cout << "Using " << host.getHostName() << " as device.\n\n";

    const std::vector<MC::Lower32BitSample> want_match = {
        { MC::StructureType::Village, MC::BlockPos{-1531, 0, 1294}, 1 },
        { MC::StructureType::Village, MC::BlockPos{-365, 0,  -316}, 1 },
        { MC::StructureType::Village, MC::BlockPos{802, 0,  -844}, 1 },
        { MC::StructureType::Village, MC::BlockPos{2971, 0,   643}, 1 },
        { MC::StructureType::Village, MC::BlockPos{3419, 0,  2803}, 1 },
        { MC::StructureType::Village, MC::BlockPos{-325, 0, -957}, 1 },
        { MC::StructureType::BuriedTreasure, MC::BlockPos{-232, 64, 1160}, 0 }
    };
    const std::vector<MC::JavaLCGSample> lcg_match = {
        { MC::JavaLCGType::TrialChamber, MC::BlockPos{-328, 0, 696}, 0 },
        { MC::JavaLCGType::TrialChamber, MC::BlockPos{-1448, 0, 648}, 0 },
        { MC::JavaLCGType::TrialChamber, MC::BlockPos{104, 0, 584}, 0 },
        { MC::JavaLCGType::TrialChamber, MC::BlockPos{-296, 0, -328}, 0 }
    };
    const std::vector<MC::Upper32BitSample> biome_match = {
        { MC::BlockPos{-232, 135, 430}, MC::BiomeType::megaTaiga },
        { MC::BlockPos{-1400, 136, 513}, MC::BiomeType::meadow },
        { MC::BlockPos{-2145, 75, 992}, MC::BiomeType::roofedForest },
        { MC::BlockPos{-2889, 64, -17}, MC::BiomeType::swampland },
        { MC::BlockPos{-137, 98, 60}, MC::BiomeType::forest },
        { MC::BlockPos{-1350, 70, 1000}, MC::BiomeType::plains }
    };

    MT19937 mt(host, want_match, MAX_MATCHES);
    JavaLCG lcg(lcg_match);
    High32 high(biome_match, LARGE_BIOMES_WORLD);

    std::vector<uint32_t> lower_matches;
    const auto start = std::chrono::steady_clock::now();
    for (uint64_t off = 0; off < 0x100000000ULL; off += WORK_SIZE) {
        std::vector<uint32_t> matches;
        mt.tryMatchFromOffset(static_cast<uint32_t>(off), matches, WORK_SIZE);
        if (!matches.empty()) {
            std::cout << "Found lower 32 for batch " << off/WORK_SIZE+1 << ": ";
            for (std::size_t i = 0; i < matches.size(); ++i) {
                std::cout << matches[i] << (i + 1 < matches.size() ? ", " : "");
            }
            std::cout << "\n\n";
            lower_matches.insert(lower_matches.end(), matches.begin(), matches.end());
        }
    }

    int match_count = 0;
    for (uint32_t low : lower_matches) {
        std::vector<uint16_t> mid_matches;
        lcg.searchMid16(low, mid_matches);
        if (!mid_matches.empty()) {
            std::cout << "Found mid 16 for lower " << low << ": ";
            for (std::size_t i = 0; i < mid_matches.size(); ++i) {
                std::cout << mid_matches[i] << (i + 1 < mid_matches.size() ? ", " : "");
            }
            std::cout << "\n\n";
        }
        for (uint16_t mid : mid_matches) {
            std::vector<uint16_t> top_matches;
            high.searchTop16(low, mid, top_matches);
            for (uint16_t top : top_matches) {
                const uint64_t seed = (static_cast<uint64_t>(top) << 48)
                    | (static_cast<uint64_t>(mid) << 32)
                    | low;
                std::cout << "Found seed: " << static_cast<int64_t>(seed) << "\n\n";
                ++match_count;
            }
        }
    }

    const auto end = std::chrono::steady_clock::now();
    const auto duration = std::chrono::duration_cast<std::chrono::seconds>(end - start);
    std::cout << "Program finished; Found " << match_count << " matches; " ;
    std::cout << "Elapsed time: " << duration.count() << "s\n\n";
}
