//
// Created by imt96 on 22/12/2026.
//

#include "High32.h"

#include "generator.h"

#include <stdexcept>

High32::High32(std::vector<MC::Upper32BitSample> want_match, const int large_biomes)
    : m_want(std::move(want_match)), m_large(large_biomes ? 1 : 0) {
    if (m_want.empty())
        throw std::runtime_error("use at least one biome sample");
}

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
    Generator gen{};
    setupGenerator(&gen, MC_26_3, m_large ? LARGE_BIOMES : 0);
    for (uint32_t top = 0; top < 65536; ++top) {
        const uint64_t seed = (static_cast<uint64_t>(top) << 48)
            | (static_cast<uint64_t>(mid16) << 32)
            | low32;
        applySeed(&gen, DIM_OVERWORLD, seed);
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
