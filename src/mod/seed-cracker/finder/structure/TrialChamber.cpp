#include "TrialChamber.h"

bool TrialChamber::findStructureInChunk(ChunkSnapshot const& chunk, BlockPos& outPos) {
    if (!chunk.isOverworld() || !chunk.heightRangeOk()) {
        return false;
    }
    if (columnPattern.tryGetMatch(chunk, outPos) || hallwayPattern.tryGetMatch(chunk, outPos)) {
        return true;
    }
    return false;
}
