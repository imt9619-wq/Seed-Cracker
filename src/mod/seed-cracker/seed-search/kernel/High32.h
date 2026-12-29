//
// Created by imt96 on 22/12/2026.
//

#pragma once
#include "../MC.h"
#include <cstdint>
#include <vector>

class High32 {
    std::vector<MC::Upper32BitSample> m_want;
    int m_large = 0;
public:
    High32(std::vector<MC::Upper32BitSample> want_match, int large_biomes = 0);
    bool matchesSeed(uint64_t seed) const;
    void searchTop16(uint32_t low32, uint16_t mid16, std::vector<uint16_t>& cpy_top_to) const;
};
