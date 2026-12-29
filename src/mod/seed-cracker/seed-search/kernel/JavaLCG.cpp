//
// Created by imt96 on 23/12/2026.
//

#include "JavaLCG.h"

#include "rng.h"

#include <stdexcept>

namespace {

struct Candidate {
    int rx;
    int rz;
    int ox;
    int oz;
    int range;
    uint64_t salt;
    int triangular;
};

int spread_offset(uint64_t* state, const int range, const int triangular) {
    const int a = nextInt(state, range);
    if (!triangular)
        return a;
    return (a + nextInt(state, range)) / 2;
}

bool chunk_matches(const uint64_t seed, const Candidate& candidate) {
    uint64_t state = seed;
    setSeed(&state,
            seed
            + static_cast<uint64_t>(candidate.rx) * 341873128712ULL
            + static_cast<uint64_t>(candidate.rz) * 132897987541ULL
            + candidate.salt);
    const int ox = spread_offset(&state, candidate.range, candidate.triangular);
    const int oz = spread_offset(&state, candidate.range, candidate.triangular);
    return ox == candidate.ox && oz == candidate.oz;
}

bool sample_matches(const uint64_t seed, const MC::JavaLCGSample& sample) {
    const MC::BlockPos& pos = std::get<1>(sample);
    const int tol = std::get<2>(sample);
    const auto [spacing, sep, salt, triangular] = MC::STParamsFromJavaLCG(std::get<0>(sample));
    const int range = spacing - sep;
    const int base_cx = pos.x >> 4;
    const int base_cz = pos.z >> 4;

    for (int dx = -tol; dx <= tol; ++dx) {
        for (int dz = -tol; dz <= tol; ++dz) {
            const int cx = base_cx + dx;
            const int cz = base_cz + dz;
            const int rx = MC::floor_div(cx, spacing);
            const int rz = MC::floor_div(cz, spacing);
            const Candidate candidate{
                rx,
                rz,
                cx - rx * spacing,
                cz - rz * spacing,
                range,
                salt,
                triangular
            };
            if (candidate.ox >= range || candidate.oz >= range)
                continue;
            if (chunk_matches(seed, candidate))
                return true;
        }
    }
    return false;
}

}  // namespace

JavaLCG::JavaLCG(std::vector<MC::JavaLCGSample> want_match)
    : m_want(std::move(want_match)) {
    if (m_want.empty())
        throw std::runtime_error("use at least one Java LCG structure sample");

    for (const auto& sample : m_want) {
        const MC::BlockPos& pos = std::get<1>(sample);
        const int tol = std::get<2>(sample);
        const auto [spacing, sep, salt, triangular] = MC::STParamsFromJavaLCG(std::get<0>(sample));
        (void)salt;
        (void)triangular;
        const int range = spacing - sep;
        const int base_cx = pos.x >> 4;
        const int base_cz = pos.z >> 4;
        int added = 0;
        for (int dx = -tol; dx <= tol; ++dx) {
            for (int dz = -tol; dz <= tol; ++dz) {
                const int cx = base_cx + dx;
                const int cz = base_cz + dz;
                const int rx = MC::floor_div(cx, spacing);
                const int rz = MC::floor_div(cz, spacing);
                if (cx - rx * spacing < range && cz - rz * spacing < range)
                    ++added;
            }
        }
        if (added == 0)
            throw std::runtime_error("Java LCG structure sample is outside every placement range");
    }
}

bool JavaLCG::matchesSeed(const uint64_t seed) const {
    for (const auto& sample : m_want) {
        if (!sample_matches(seed, sample))
            return false;
    }
    return true;
}

void JavaLCG::searchMid16(const uint32_t low32, std::vector<uint16_t>& cpy_mid_to) const {
    cpy_mid_to.clear();
    for (uint32_t mid = 0; mid < 65536; ++mid) {
        const uint64_t seed = (static_cast<uint64_t>(mid) << 32) | low32;
        if (matchesSeed(seed))
            cpy_mid_to.push_back(static_cast<uint16_t>(mid));
    }
}
