#pragma once

#include "../MCStructure.h"

// Desert pyramid: 21x21 sandstone temple. The ground-floor wind rose is orange
// terracotta around one blue terracotta block, with a stone pressure plate below.
class DesertTemple : public MCStructure {
public:
    bool findStructureInChunk(ChunkSnapshot const& chunk, BlockPos& outPos) override;
    char const* name() const override { return "DesertTemple"; }
};
