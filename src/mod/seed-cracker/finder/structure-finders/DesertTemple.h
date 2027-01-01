#pragma once

#include "../MCStructure.h"

// Desert pyramid: 21x21 sandstone temple. The ground-floor wind rose is orange
// terracotta around one blue terracotta block, with a stone pressure plate below.
class DesertTemple : public MCStructure {
public:
    bool findStructureInChunk(ChunkSnapshot const& chunk, MC::BlockPos& outPos) override;
    char const* name() const override { return "DesertTemple"; }

    std::variant<MC::JavaLCGType, MC::StructureType> seedSearchID() override {
        return MC::StructureType::DesertTemple;
    }
    int seedSearchChunkWithin() override { return 1; }
};
