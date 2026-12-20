#include "WitchHut.h"

#include <cctype>
#include <cstdlib>
#include <string>

namespace {
std::string lowerCopy(std::string value) {
    for (char& ch : value) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return value;
}

bool nameContains(std::string const& name, std::string_view token) {
    return lowerCopy(name).find(token) != std::string::npos;
}

bool isSwampBiome(std::string const& biome) {
    std::string const name = lowerCopy(biome);
    return name.find("mangrove") == std::string::npos
        && (name.find("swamp") != std::string::npos || name.find("swampland") != std::string::npos);
}
} // namespace

bool WitchHut::findStructureInChunk(ChunkSnapshot const& chunk, BlockPos& outPos) {
    if (!chunk.isOverworld() || !chunk.heightRangeOk()) {
        return false;
    }

    short const yMin = chunk.minY();
    short const yMax = chunk.maxY();

    for (int localX = 0; localX < 16; ++localX) {
        for (int localZ = 0; localZ < 16; ++localZ) {
            for (int y = yMin; y < yMax; ++y) {
                if (!nameContains(chunk.blockName(localX, y, localZ), "cauldron")) {
                    continue;
                }

                bool craftingTable = false;
                bool spruce = false;
                bool oakSupport = false;
                bool flowerPot = false;

                for (int dx = -6; dx <= 6; ++dx) {
                    for (int dz = -6; dz <= 6; ++dz) {
                        int const x = localX + dx;
                        int const z = localZ + dz;
                        if (!ChunkSnapshot::inChunk(x, z)) {
                            continue;
                        }
                        for (int dy = -4; dy <= 4; ++dy) {
                            int const yy = y + dy;
                            if (yy < yMin || yy >= yMax) {
                                continue;
                            }
                            std::string const& nearby = chunk.blockName(x, yy, z);
                            if (nameContains(nearby, "crafting_table")
                                && std::abs(dx) <= 3 && std::abs(dz) <= 3 && std::abs(dy) <= 2) {
                                craftingTable = true;
                            }
                            if (nameContains(nearby, "spruce_planks")
                                || nameContains(nearby, "spruce_stairs")
                                || nameContains(nearby, "spruce_slab")) {
                                spruce = true;
                            }
                            if (nameContains(nearby, "oak_log")
                                || nameContains(nearby, "oak_wood")
                                || nameContains(nearby, "oak_fence")) {
                                oakSupport = true;
                            }
                            if (nameContains(nearby, "flower_pot") || nameContains(nearby, "potted_")) {
                                flowerPot = true;
                            }
                        }
                    }
                }

                if (!(craftingTable && spruce && oakSupport && flowerPot)) {
                    continue;
                }

                std::string const biome = chunk.biomeName(localX, y, localZ);
                if (!biome.empty() && !isSwampBiome(biome) && lowerCopy(biome).find("river") == std::string::npos) {
                    continue;
                }

                outPos = chunk.worldPos(localX, y, localZ);
                return true;
            }
        }
    }

    return false;
}
