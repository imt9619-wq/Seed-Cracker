#include "Outpost.h"

bool Outpost::findStructureInChunk(ChunkSnapshot const& chunk, BlockPos& outPos) {
    if (!chunk.isOverworld() || !chunk.heightRangeOk()) {
        return false;
    }

    short const yMin = chunk.minY();
    short const yMax = chunk.maxY();

    int darkOakLogs = 0;
    int darkOakPlanks = 0;
    int birchPlanks = 0;
    int darkOakFences = 0;
    int banners = 0;
    int chests = 0;
    bool haveAnchor = false;
    BlockPos anchor{};

    for (int localX = 0; localX < 16; ++localX) {
        for (int localZ = 0; localZ < 16; ++localZ) {
            for (int y = yMin; y < yMax; ++y) {
                if (chunk.isAir(localX, y, localZ)) {
                    continue;
                }

                std::string const& name = chunk.blockName(localX, y, localZ);
                if (MCStructure::isBlockName(name, "dark_oak_log") || MCStructure::isBlockName(name, "dark_oak_wood")) {
                    ++darkOakLogs;
                    if (!haveAnchor) {
                        anchor = chunk.worldPos(localX, y, localZ);
                        haveAnchor = true;
                    }
                } else if (MCStructure::isAnyBlockName(name, {"dark_oak_planks", "dark_oak_slab", "dark_oak_stairs"})) {
                    ++darkOakPlanks;
                } else if (MCStructure::isAnyBlockName(name, {"birch_planks", "birch_slab", "birch_stairs"})) {
                    ++birchPlanks;
                } else if (MCStructure::isBlockName(name, "dark_oak_fence")) {
                    ++darkOakFences;
                } else if (MCStructure::isAnyBlockName(name, {"wall_banner", "standing_banner"})) {
                    ++banners;
                    anchor = chunk.worldPos(localX, y, localZ);
                    haveAnchor = true;
                } else if (chunk.isChest(localX, y, localZ)) {
                    ++chests;
                    if (!haveAnchor || banners == 0) {
                        anchor = chunk.worldPos(localX, y, localZ);
                        haveAnchor = true;
                    }
                }
            }
        }
    }

    bool const towerWood = darkOakLogs >= 12 && darkOakPlanks >= 12 && birchPlanks >= 12;
    bool const towerLoot = chests >= 1 || banners >= 1;
    if (towerWood && towerLoot && darkOakFences >= 4) {
        outPos = anchor.add({-6, 0 , 12});
        return true;
    }

    return false;
}
