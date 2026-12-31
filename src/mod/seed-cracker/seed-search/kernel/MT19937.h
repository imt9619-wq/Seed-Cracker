//
// Created by imt96 on 15/12/2026.
//

#pragma once
#include "../Kernel.h"
#include "../MC.h"
#include <vector>


class MT19937: public Kernel{
    cl::Buffer r_seed_buf;
    cl::Buffer spacing_buf;
    cl::Buffer triangular_buf;
    cl::Buffer ox_buf;
    cl::Buffer oz_buf;
    cl::Buffer c_intervals_buf;
    cl::Buffer seed_read_buf;
    size_t c_max_matches;
public:
    MT19937(Host& host, const std::vector<MC::Lower32BitSample>& want_match, size_t max_matches = 1u << 12);
    void tryMatchFromOffset(uint32_t batch_offset, std::vector<uint32_t>& cpy_seed_to, size_t work_size=1u<<26);
};