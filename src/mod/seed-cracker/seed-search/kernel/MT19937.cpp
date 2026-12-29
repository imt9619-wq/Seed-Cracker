//
// Created by imt96 on 15/12/2026.
//

#include "MT19937.h"
#include <CL/opencl.hpp>
#include <algorithm>

MT19937::MT19937(Host& host, std::vector<MC::Lower32BitSample> want_match, const size_t max_matches)
    : Kernel(host, "MT19937"), c_max_matches(max_matches) {

    std::ranges::stable_sort(want_match, [](const MC::Lower32BitSample& a, const MC::Lower32BitSample& b) {
        return std::get<2>(a) < std::get<2>(b);
    });

    std::vector<uint32_t> cl_base32;
    std::vector<int> cl_count;
    std::vector<uint32_t> cl_range;
    std::vector<int> cl_tri;
    std::vector<int> cl_ox;
    std::vector<int> cl_oz;

    for (const auto& sample : want_match) {
        const MC::BlockPos& pos = std::get<1>(sample);
        const int c_tol = std::get<2>(sample);
        const auto [c_spacing, c_sep, c_salt, c_triangular] = MC::STParamsFromStructureType(std::get<0>(sample));
        const int range = c_spacing - c_sep;

        cl_range.push_back(static_cast<uint32_t>(range));
        cl_tri.push_back(c_triangular);

        const int base_cx = pos.x >> 4;
        const int base_cz = pos.z >> 4;
        int added = 0;

        for (int dx = -c_tol; dx <= c_tol; ++dx) {
            for (int dz = -c_tol; dz <= c_tol; ++dz) {
                const int cx = base_cx + dx;
                const int cz = base_cz + dz;
                const int rx = MC::floor_div(cx, c_spacing);
                const int rz = MC::floor_div(cz, c_spacing);
                const int ox = cx - rx * c_spacing;
                const int oz = cz - rz * c_spacing;
                if (ox >= range || oz >= range) continue;

                const uint64_t b = static_cast<uint64_t>(rx) * 341873128712ULL +
                                   static_cast<uint64_t>(rz) * 132897987541ULL +
                                   c_salt;
                cl_base32.push_back(static_cast<uint32_t>(b & 0xFFFFFFFFULL));
                cl_ox.push_back(ox);
                cl_oz.push_back(oz);
                ++added;
            }
        }
        cl_count.push_back(added);
    }

    r_seed_buf      = newBuf(cl_base32.size() * sizeof(uint32_t), cl_base32.data());
    c_intervals_buf = newBuf(cl_count.size() * sizeof(int), cl_count.data());
    spacing_buf     = newBuf(cl_range.size() * sizeof(uint32_t), cl_range.data());
    triangular_buf  = newBuf(cl_tri.size() * sizeof(int), cl_tri.data());
    ox_buf          = newBuf(cl_ox.size() * sizeof(int), cl_ox.data());
    oz_buf          = newBuf(cl_oz.size() * sizeof(int), cl_oz.data());

    std::vector<uint32_t> zeros(max_matches + 1, 0);
    seed_read_buf = newBuf(zeros.size() * sizeof(uint32_t), zeros.data(), CL_MEM_READ_WRITE);

    const int num_structures = static_cast<int>(want_match.size());
    const auto max_m = static_cast<uint32_t>(max_matches);
    m_kernel.setArg(0, r_seed_buf);
    m_kernel.setArg(1, c_intervals_buf);
    m_kernel.setArg(2, spacing_buf);
    m_kernel.setArg(3, triangular_buf);
    m_kernel.setArg(4, ox_buf);
    m_kernel.setArg(5, oz_buf);
    m_kernel.setArg(6, seed_read_buf);
    m_kernel.setArg(7, num_structures);
    m_kernel.setArg(8, max_m);
    m_kernel.setArg(9, 0u);
}

void MT19937::tryMatchFromOffset(const uint32_t batch_offset, std::vector<uint32_t>& cpy_seed_to, const size_t work_size) {
    const size_t words = c_max_matches + 1;
    std::vector<uint32_t> zeros(words, 0);
    writeBuf(seed_read_buf, words * sizeof(uint32_t), zeros.data());
    m_kernel.setArg(9, batch_offset);

    std::vector<uint32_t> raw(words);
    enqueueKernelDo(seed_read_buf, words * sizeof(uint32_t), raw.data(), work_size, 0);

    const uint32_t stored = std::min(raw[0], static_cast<uint32_t>(c_max_matches));
    cpy_seed_to.assign(raw.begin() + 1, raw.begin() + 1 + stored);
}
