#include "DesertTemple.h"

namespace {
constexpr int kOrangeOffsets[][2] = {
    { 0, -3},
    { 0, -2},
    {-1, -1},
    { 1, -1},
    {-2,  0},
    { 2,  0},
    {-3,  0},
    { 3,  0},
    {-1,  1},
    { 1,  1},
    { 0,  2},
    { 0,  3},
};
} // namespace

bool DesertTemple::findStructureInChunk(ChunkSnapshot const& chunk, BlockPos& outPos) {
    if (!chunk.isOverworld() || !chunk.heightRangeOk()) {
        return false;
    }

    short const yMin = chunk.minY();
    short const yMax = chunk.maxY();

    for (int localX = 0; localX < 16; ++localX) {
        for (int localZ = 0; localZ < 16; ++localZ) {
            for (int y = yMin; y < yMax; ++y) {
                if (!MCStructure::isBlockName(chunk.blockName(localX, y, localZ), "blue_terracotta")) {
                    continue;
                }

                int orangeInside = 0;
                int orangeMatched = 0;
                for (auto const& offset : kOrangeOffsets) {
                    int const ox = localX + offset[0];
                    int const oz = localZ + offset[1];
                    if (!ChunkSnapshot::inChunk(ox, oz)) {
                        continue;
                    }
                    ++orangeInside;
                    if (MCStructure::isBlockName(chunk.blockName(ox, y, oz), "orange_terracotta")) {
                        ++orangeMatched;
                    }
                }

                if (orangeInside < 6 || orangeMatched < 6 || orangeMatched * 2 < orangeInside) {
                    continue;
                }

                bool sandstoneNearby = false;
                for (int dx = -1; dx <= 1 && !sandstoneNearby; ++dx) {
                    for (int dz = -1; dz <= 1; ++dz) {
                        int const sx = localX + dx;
                        int const sz = localZ + dz;
                        if (!ChunkSnapshot::inChunk(sx, sz)) {
                            continue;
                        }
                        if (chunk.blockName(sx, y, sz).find("sandstone") != std::string::npos) {
                            sandstoneNearby = true;
                            break;
                        }
                    }
                }
                if (!sandstoneNearby) {
                    continue;
                }

                outPos = chunk.worldPos(localX, y, localZ);
                return true;
            }
        }
    }

    return false;
}
