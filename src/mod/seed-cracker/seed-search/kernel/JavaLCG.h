//
// Created by imt96 on 23/12/2026.
//

#pragma once
#include "../MC.h"
#include <cstdint>
#include <vector>

class JavaLCG {
    std::vector<MC::JavaLCGSample> m_want;
public:
    explicit JavaLCG(std::vector<MC::JavaLCGSample> want_match);
    bool matchesSeed(uint64_t seed) const;
    void searchMid16(uint32_t low32, std::vector<uint16_t>& cpy_mid_to) const;
};
