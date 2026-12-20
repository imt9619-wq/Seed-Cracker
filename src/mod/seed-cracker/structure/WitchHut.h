#pragma once

#include "MCStructure.h"

// Swamp hut: spruce hut on oak-log stilts, with a cauldron, crafting table,
// and potted red mushroom. Bedrock fills the cauldron with a potion.
class WitchHut : public MCStructure {
public:
    bool findStructureInChunk(ChunkSnapshot const& chunk, BlockPos& outPos) override;
    char const* name() const override { return "WitchHut"; }
};
