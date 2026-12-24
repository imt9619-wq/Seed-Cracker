#include "TrialChamber.h"

namespace {
bool chunkContains(ChunkSnapshot const& chunk, int worldX, int y, int worldZ) {
    int const localX = worldX - chunk.pos().x * 16;
    int const localZ = worldZ - chunk.pos().z * 16;
    return ChunkSnapshot::inChunk(localX, localZ) && y >= chunk.minY() && y < chunk.maxY();
}

bool blockMatches(ChunkSnapshot const& chunk, int worldX, int y, int worldZ, char const* block) {
    if (!chunkContains(chunk, worldX, y, worldZ)) {
        return false;
    }
    int const localX = worldX - chunk.pos().x * 16;
    int const localZ = worldZ - chunk.pos().z * 16;
    return MCStructure::isBlockName(chunk.blockName(localX, y, localZ), block);
}

std::uint64_t posKey(BlockPos const& pos) {
    std::uint64_t const x = static_cast<std::uint32_t>(pos.x);
    std::uint64_t const y = static_cast<std::uint32_t>(pos.y) & 0xFFFFu;
    std::uint64_t const z = static_cast<std::uint32_t>(pos.z);
    return (x << 32) ^ (z << 16) ^ y;
}

bool candleBesideVault(ChunkSnapshot const& chunk, int x, int y, int z) {
    bool sawCandleCell = false;
    for (int dx = -1; dx <= 1; ++dx) {
        for (int dz = -1; dz <= 1; ++dz) {
            if (dx == 0 && dz == 0) {
                continue;
            }
            if (!chunkContains(chunk, x + dx, y, z + dz)) {
                continue;
            }
            sawCandleCell = true;
            if (blockMatches(chunk, x + dx, y, z + dz, "red_candle")) {
                return true;
            }
        }
    }
    return !sawCandleCell;
}

StructureMatching columnPattern() {
    StructureMatching match;
    match.origin = BlockPos{0, 0, 0};
    match.wiggleMin = 0;
    match.wiggleMax = 16;
    match.mirror = false;
    match.toMatch = {
        {BlockPos{0, 0, 0}, "trial_spawner"},
        {BlockPos{0, -1, 0}, "waxed_copper"},
        {BlockPos{0, -2, 0}, "tuff_bricks"},
        {BlockPos{0, -3, 0}, "chiseled_tuff_bricks"},
        {BlockPos{0, -4, 0}, "tuff_bricks"},
        {BlockPos{0, 3, 0}, "polished_tuff"},
        {BlockPos{0, 4, 0}, "tuff_bricks"},
    };
    return match;
}

StructureMatching altarPattern() {
    StructureMatching match;
    match.origin = BlockPos{0, 0, 0};
    match.wiggleMin = 0;
    match.wiggleMax = 16;
    match.mirror = false;
    match.toMatch = {
        {BlockPos{0, 0, 0}, "vault"},
        {BlockPos{0, -1, 0}, "waxed_oxidized_copper_grate"},
        {BlockPos{0, 2, 0}, "waxed_copper_bulb"},
    };
    return match;
}
} // namespace

bool TrialChamber::findStructureInChunk(ChunkSnapshot const& chunk, BlockPos& outPos) {
    if (!chunk.isOverworld() || !chunk.heightRangeOk()) {
        return false;
    }

    if (!scanChunkSet_ || scanChunk_.x != chunk.pos().x || scanChunk_.z != chunk.pos().z) {
        scanChunk_ = chunk.pos();
        scanChunkSet_ = true;
        columnStarted_ = false;
        altarStarted_ = false;
    }

    StructureMatching column = columnPattern();
    BlockPos cursor = columnAfter_;
    BlockPos const* after = columnStarted_ ? &cursor : nullptr;
    while (column.tryGetMatch(chunk, outPos, after)) {
        columnAfter_ = outPos;
        columnStarted_ = true;
        cursor = outPos;
        after = &cursor;
        if (reported_.insert(posKey(outPos)).second) {
            return true;
        }
    }

    StructureMatching altar = altarPattern();
    cursor = altarAfter_;
    after = altarStarted_ ? &cursor : nullptr;
    while (altar.tryGetMatch(chunk, outPos, after)) {
        altarAfter_ = outPos;
        altarStarted_ = true;
        cursor = outPos;
        after = &cursor;
        if (!candleBesideVault(chunk, outPos.x, outPos.y, outPos.z)) {
            continue;
        }
        if (reported_.insert(posKey(outPos)).second) {
            return true;
        }
    }

    columnStarted_ = false;
    altarStarted_ = false;
    return false;
}
