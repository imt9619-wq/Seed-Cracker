//
// Created by imt96 on 25/12/2026.
//

#pragma once
#include "../MCStructure.h"


class Village : public MCStructure {
    const StructureMatching villagePattern;
public:
    bool findStructureInChunk(ChunkSnapshot const& chunk, MC::BlockPos& outPos) override;
    [[nodiscard]] char const* name() const override;
    std::variant<MC::JavaLCGType, MC::StructureType> seedSearchID() override {
        return MC::StructureType::Village;
    }
    int seedSearchChunkWithin() override { return 1; }
    Village(): villagePattern{
        {
            {BlockPos{0, 0, 0}, "bell"}
        },
        BlockPos{0, 0, 0},
        0, 16, 0
    }{}
};
