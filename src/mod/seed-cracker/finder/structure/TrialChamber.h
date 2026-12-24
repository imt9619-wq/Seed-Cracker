#pragma once

#include "MCStructure.h"

#include "mc/world/level/ChunkPos.h"

#include <cstdint>
#include <unordered_set>

// Trial chamber centers are either the tall central spawner column
// or the ominous vault altar. The center is not locked to one chunk offset.
class TrialChamber : public MCStructure {
public:
    bool findStructureInChunk(ChunkSnapshot const& chunk, BlockPos& outPos) override;
    char const* name() const override { return "TrialChamber"; }

private:
    std::unordered_set<std::uint64_t> reported_;
    BlockPos columnAfter_{};
    BlockPos altarAfter_{};
    ChunkPos scanChunk_{};
    bool columnStarted_ = false;
    bool altarStarted_ = false;
    bool scanChunkSet_ = false;
};
