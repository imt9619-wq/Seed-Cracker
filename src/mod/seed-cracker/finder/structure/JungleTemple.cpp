#include "JungleTemple.h"

namespace {
StructureMatching templePattern() {
    StructureMatching match;
    match.origin = BlockPos{7, 0, 1};
    match.wiggleMin = 0;
    match.wiggleMax = 1;
    match.mirror = false;
    match.toMatch = {
        {BlockPos{1, 0, 8}, "tripwire_hook"},
        {BlockPos{4, 0, 8}, "tripwire_hook"},
        {BlockPos{7, 0, 1}, "tripwire_hook"},
        {BlockPos{7, 0, 5}, "tripwire_hook"},
        {BlockPos{8, 1, 12}, "lever"},
        {BlockPos{9, 1, 12}, "lever"},
        {BlockPos{10, 1, 12}, "lever"},
        {BlockPos{3, 1, 1}, "dispenser"},
    };
    return match;
}
} // namespace

bool JungleTemple::findStructureInChunk(ChunkSnapshot const& chunk, BlockPos& outPos) {
    if (!chunk.isOverworld() || !chunk.heightRangeOk()) {
        return false;
    }
    StructureMatching match = templePattern();
    return match.tryGetMatch(chunk, outPos);
}
