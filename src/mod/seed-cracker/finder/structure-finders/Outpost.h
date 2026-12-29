#pragma once

#include "../MCStructure.h"

// Pillager outpost watchtower: dark oak frame, birch plank floors, cobblestone
// base, dark oak fences, a chest, and ominous banners.
class Outpost : public MCStructure {
public:
    bool findStructureInChunk(ChunkSnapshot const& chunk, MC::BlockPos& outPos) override;
    char const* name() const override { return "Outpost"; }
    std::variant<MC::JavaLCGType, MC::StructureType> seedSearchID() override {
        return MC::StructureType::Outpost;
    }
    int seedSearchChunkWithin() override { return 1; }
};
