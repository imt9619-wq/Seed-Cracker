#pragma once

#include "MCStructure.h"

// Jungle pyramid: mossy cobblestone temple with tripwire hooks, dispensers,
// levers, and sticky pistons in the puzzle and trap rooms.
class JungleTemple : public MCStructure {
public:
    bool findStructureInChunk(ChunkSnapshot const& chunk, BlockPos& outPos) override;
    char const* name() const override { return "JungleTemple"; }
};
