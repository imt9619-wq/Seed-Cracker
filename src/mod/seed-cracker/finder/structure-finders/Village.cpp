//
// Created by imt96 on 25/12/2026.
//

#include "Village.h"

bool Village::findStructureInChunk(ChunkSnapshot const& chunk, MC::BlockPos& outPos) {
    return villagePattern.tryGetMatch(chunk, outPos);
}

char const* Village::name() const {
    return "Village";
}