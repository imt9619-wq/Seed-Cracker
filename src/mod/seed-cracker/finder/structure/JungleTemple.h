#pragma once

#include "../MCStructure.h"

// Jungle pyramid starts at the chunk northwest corner. Tripwire hooks and
// levers stay at fixed local positions inside that start chunk.
class JungleTemple : public MCStructure {
public:
    bool findStructureInChunk(ChunkSnapshot const& chunk, BlockPos& outPos) override;
    char const* name() const override { return "JungleTemple"; }
};
