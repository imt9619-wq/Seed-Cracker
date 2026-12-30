//
// Created by imt96 on 30/12/2026.
//

#pragma once
#include "Host.h"
#include "MC.h"


#include <ll/api/io/Logger.h>

struct SeedSearch {
    
    Host& host;
    std::vector<MC::Lower32BitSample> l32Sample;
    std::vector<MC::JavaLCGSample> JLcgSample;
    std::vector<MC::Upper32BitSample> u32Sample;
    const size_t MAX_MATCHES = 4096;
    const size_t WORK_SIZE = 1ull << 26;
    const int LARGE_BIOMES_WORLD = 0;


};