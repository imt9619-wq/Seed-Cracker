inline uint mt_step(uint prev, uint i) {
    return 1812433253u * (prev ^ (prev >> 30)) + i;
}

inline uint mt_temper_mod(uint a, uint b, uint m, uint range) {
    uint y = (a & 0x80000000u) | (b & 0x7FFFFFFFu);
    uint v = m ^ (y >> 1) ^ ((y & 1u) ? 0x9908B0DFu : 0u);
    v ^= v >> 11;
    v ^= (v << 7) & 0x9D2C5680u;
    v ^= (v << 15) & 0xEFC60000u;
    v ^= v >> 18;
    return v % range;
}

void mt_bedrock_offset(uint seed, uint range, int triangular, int* out_x, int* out_z) {
    int needed = triangular ? 4 : 2;
    uint h0 = seed;
    uint h1 = 0, h2 = 0, h3 = 0, h4 = 0;
    uint prev = seed;

    for (int i = 1; i <= needed; ++i) {
        prev = mt_step(prev, (uint)i);
        if (i == 1) h1 = prev;
        else if (i == 2) h2 = prev;
        else if (i == 3) h3 = prev;
        else h4 = prev;
    }
    for (int i = needed + 1; i <= 396; ++i) {
        prev = mt_step(prev, (uint)i);
    }

    uint t0 = mt_step(prev, 397u);
    uint d0 = mt_temper_mod(h0, h1, t0, range);
    uint t1 = mt_step(t0, 398u);
    uint d1 = mt_temper_mod(h1, h2, t1, range);
    if (!triangular) {
        *out_x = (int)d0;
        *out_z = (int)d1;
        return;
    }

    uint t2 = mt_step(t1, 399u);
    uint d2 = mt_temper_mod(h2, h3, t2, range);
    uint t3 = mt_step(t2, 400u);
    uint d3 = mt_temper_mod(h3, h4, t3, range);
    *out_x = (int)((d0 + d1) >> 1);
    *out_z = (int)((d2 + d3) >> 1);
}

__kernel void MT19937(
    __global const uint* c_base32,
    __global const int*  s_count,
    __global const uint* s_range,
    __global const int*  s_tri,
    __global const int*  c_ox,
    __global const int*  c_oz,
    __global uint*       out_buf,
    const int            num_structures,
    const uint           max_matches,
    const uint           batch_offset
) {
    uint s32 = (uint)get_global_id(0) + batch_offset;

    int start = 0;
    for (int s = 0; s < num_structures; ++s) {
        int count = s_count[s];
        uint range = s_range[s];
        int tri = s_tri[s];

        int matched = 0;
        for (int j = 0; j < count; ++j) {
            int idx = start + j;
            int tx, tz;
            mt_bedrock_offset(c_base32[idx] + s32, range, tri, &tx, &tz);
            if (tx == c_ox[idx] && tz == c_oz[idx]) {
                matched = 1;
                break;
            }
        }
        if (!matched) return;
        start += count;
    }

    uint slot = (uint)atomic_add((volatile __global int*)out_buf, 1);
    if (slot < max_matches) {
        out_buf[1u + slot] = s32;
    }
}