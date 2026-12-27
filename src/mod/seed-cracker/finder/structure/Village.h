//
// Created by imt96 on 25/12/2026.
//

#pragma once
#include "finder/MCStructure.h"


class Village : public MCStructure {
    const StructureMatching villagePattern;
public:
    bool findStructureInChunk(ChunkSnapshot const& chunk, BlockPos& outPos) override;
    char const* name() const override;
    Village(): villagePattern{
        {
            {BlockPos{0, 0, 0}, "bell"}
        },
        BlockPos{0, 0, 0},
        0, 16, 0
    }{}
};
