#pragma once

#include "MCStructure.h"

// Swamp hut starts at the chunk northwest corner. The cauldron sits at local 4, 6.
class WitchHut : public MCStructure {
public:
    bool findStructureInChunk(ChunkSnapshot const& chunk, BlockPos& outPos) override;
    char const* name() const override { return "WitchHut"; }
};
