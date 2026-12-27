#pragma once

#include "../MCStructure.h"

// Pillager outpost watchtower: dark oak frame, birch plank floors, cobblestone
// base, dark oak fences, a chest, and ominous banners.
class Outpost : public MCStructure {
public:
    bool findStructureInChunk(ChunkSnapshot const& chunk, BlockPos& outPos) override;
    char const* name() const override { return "Outpost"; }
};
