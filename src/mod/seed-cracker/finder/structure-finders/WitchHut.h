#pragma once

#include "../MCStructure.h"

// Swamp hut starts at the chunk northwest corner. The cauldron sits at local 4, 6.
class WitchHut : public MCStructure {
    const StructureMatching hutPattern;
public:
    bool findStructureInChunk(ChunkSnapshot const& chunk, MC::BlockPos& outPos) override;
    char const* name() const override { return "WitchHut"; }
    std::variant<MC::JavaLCGType, MC::StructureType> seedSearchID() override {
        return MC::StructureType::WitchHut;
    }
    WitchHut(): hutPattern{
        {
            {BlockPos{4, 0, 6}, "cauldron"},
            {BlockPos{3, 0, 6}, "crafting_table"},
            {BlockPos{1, 1, 5}, "flower_pot"},
            {BlockPos{1, 0, 2}, "oak_log"},
            {BlockPos{5, 0, 2}, "oak_log"},
        },
        BlockPos{8, 0, 8}
    }{}
    int seedSearchChunkWithin() override { return 1; }
};
