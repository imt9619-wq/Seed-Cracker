#pragma once

#include "../MCStructure.h"

// Trial chamber centers are either the tall central spawner column
// or the ominous vault altar. The center is not locked to one chunk offset.
class TrialChamber : public MCStructure {
    const StructureMatching hallwayPattern;
    const StructureMatching columnPattern;
public:
    bool findStructureInChunk(ChunkSnapshot const& chunk, MC::BlockPos& outPos) override;
    [[nodiscard]] char const* name() const override { return "TrialChamber"; }
    TrialChamber() : hallwayPattern{
        {
            {BlockPos{10, 0, 6}, "vault"},
            {BlockPos{11, 1, 5}, "red_glazed_terracotta"},
            {BlockPos{11, 1, 7}, "red_glazed_terracotta"},
            {BlockPos{10, 1, 5}, "polished_tuff_slab"},
            {BlockPos{10, 1, 7}, "polished_tuff_slab"},
            {BlockPos{10, -2, 6}, "air"},
            {BlockPos{10, -3, 6}, "air"},
            {BlockPos{10, -4, 6}, "air"},
            {BlockPos{10, -5, 6}, "air"},
            {BlockPos{10, -6, 6}, "air"},
            {BlockPos{10, -7, 6}, "air"}
        },
        BlockPos{8, -4, 6}, 0, 2
    }, columnPattern{
        {
            {BlockPos{8, 0, 3}, "vault"},
            {BlockPos{7, 0, 3}, "waxed_cut_copper_slab"},
            {BlockPos{9, 0, 3}, "waxed_cut_copper_slab"},
            {BlockPos{8, -1, 4}, "waxed_cut_copper_slab"},
            {BlockPos{8, -1, 6}, "air"},
            {BlockPos{8, -2, 6}, "air"},
            {BlockPos{8, -3, 6}, "air"},
            {BlockPos{8, -4, 6}, "air"},
            {BlockPos{10, -1, 6}, "waxed_copper_grate"},
            {BlockPos{8, -1, 8}, "waxed_copper_grate"},
            {BlockPos{6, -1, 6}, "waxed_copper_grate"}
        },
        BlockPos{8, -6, 6}, 0, 2
    }{}
    std::variant<MC::JavaLCGType, MC::StructureType> seedSearchID() override {
        return MC::JavaLCGType::TrialChamber;
    }
    int seedSearchChunkWithin() override { return 1; }
};
