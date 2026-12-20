#include "JungleTemple.h"

#include <string>

bool JungleTemple::findStructureInChunk(ChunkSnapshot const& chunk, BlockPos& outPos) {
    if (!chunk.isOverworld() || !chunk.heightRangeOk()) {
        return false;
    }

    short const yMin = chunk.minY();
    short const yMax = chunk.maxY();

    int tripwireHooks = 0;
    int dispensers = 0;
    int levers = 0;
    int stickyPistons = 0;
    int mossyCobble = 0;
    int chiseledBricks = 0;
    bool haveAnchor = false;
    BlockPos anchor{};

    for (int localX = 0; localX < 16; ++localX) {
        for (int localZ = 0; localZ < 16; ++localZ) {
            for (int y = yMin; y < yMax; ++y) {
                if (chunk.isAir(localX, y, localZ)) {
                    continue;
                }

                std::string const& name = chunk.blockName(localX, y, localZ);
                if (MCStructure::isBlockName(name, "tripwire_hook") || MCStructure::isBlockName(name, "trip_wire_hook")) {
                    ++tripwireHooks;
                    if (!haveAnchor) {
                        anchor = chunk.worldPos(localX, y, localZ);
                        haveAnchor = true;
                    }
                } else if (MCStructure::isBlockName(name, "dispenser")) {
                    ++dispensers;
                } else if (MCStructure::isBlockName(name, "lever") || chunk.isLever(localX, y, localZ)) {
                    ++levers;
                } else if (MCStructure::isBlockName(name, "sticky_piston")) {
                    ++stickyPistons;
                } else if (MCStructure::isBlockName(name, "mossy_cobblestone")) {
                    ++mossyCobble;
                } else if (MCStructure::isAnyBlockName(name, {"chiseled_stone_bricks", "chiseled_stonebrick"})) {
                    ++chiseledBricks;
                }
            }
        }
    }

    if (tripwireHooks >= 2 && dispensers >= 1 && levers >= 1 && stickyPistons >= 1 && mossyCobble >= 3) {
        outPos = anchor;
        return true;
    }

    if (tripwireHooks >= 1 && dispensers >= 2 && levers >= 2 && stickyPistons >= 2 && chiseledBricks >= 2) {
        outPos = anchor;
        return true;
    }

    return false;
}
