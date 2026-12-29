#pragma once

#include "../MCStructure.h"

// Bedrock buried treasure: one chest at chunk-local 8, 8, usually under sand or gravel
// on a beach, snowy beach, or stony shore.
class BuriedTreasure : public MCStructure {
public:
    bool findStructureInChunk(ChunkSnapshot const& chunk, MC::BlockPos& outPos) override;
    char const* name() const override { return "BuriedTreasure"; }
    std::variant<MC::JavaLCGType, MC::StructureType> seedSearchID() override {
        return MC::StructureType::BuriedTreasure;
    }
};
