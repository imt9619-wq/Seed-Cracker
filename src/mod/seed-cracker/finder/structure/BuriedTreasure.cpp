#include "BuriedTreasure.h"

namespace {
constexpr int kTreasureLocal = 8;

bool isTreasureBiome(std::string const& biome) {
    return biome.find("beach") != std::string::npos
        || biome.find("stony_shore") != std::string::npos
        || biome.find("stone_shore") != std::string::npos
        || biome.find("ocean") != std::string::npos;
}

bool isNaturalHolder(std::string const& name) {
    return name.find("sand") != std::string::npos
        || name.find("gravel") != std::string::npos
        || name.find("stone") != std::string::npos
        || name.find("dirt") != std::string::npos
        || name.find("grass") != std::string::npos
        || name.find("clay") != std::string::npos
        || name.find("ore") != std::string::npos
        || name.find("deepslate") != std::string::npos
        || name.find("tuff") != std::string::npos
        || name.find("andesite") != std::string::npos
        || name.find("granite") != std::string::npos
        || name.find("diorite") != std::string::npos;
}

bool isCover(ChunkSnapshot const& chunk, int y) {
    if (chunk.isAir(kTreasureLocal, y, kTreasureLocal)) {
        return false;
    }
    std::string const& name = chunk.blockName(kTreasureLocal, y, kTreasureLocal);
    return name.find("sand") != std::string::npos
        || name.find("gravel") != std::string::npos
        || name.find("stone") != std::string::npos
        || name.find("dirt") != std::string::npos
        || name.find("clay") != std::string::npos
        || name.find("water") != std::string::npos
        || name.find("ore") != std::string::npos
        || name.find("deepslate") != std::string::npos;
}

StructureMatching treasurePattern() {
    StructureMatching match;
    match.origin = BlockPos{kTreasureLocal, 0, kTreasureLocal};
    match.wiggleMin = 0;
    match.wiggleMax = 1;
    match.mirror = false;
    match.toMatch = {
        {BlockPos{kTreasureLocal, 0, kTreasureLocal}, "chest"},
    };
    return match;
}
} // namespace

bool BuriedTreasure::findStructureInChunk(ChunkSnapshot const& chunk, BlockPos& outPos) {
    if (!chunk.isOverworld() || !chunk.heightRangeOk()) {
        return false;
    }

    StructureMatching match = treasurePattern();
    BlockPos cursor{};
    BlockPos const* after = nullptr;
    while (match.tryGetMatch(chunk, outPos, after)) {
        cursor = outPos;
        after = &cursor;

        if (!chunk.isChest(kTreasureLocal, outPos.y, kTreasureLocal)) {
            continue;
        }

        std::string const biome = chunk.biomeName(kTreasureLocal, outPos.y, kTreasureLocal);
        if (!isTreasureBiome(biome)) {
            continue;
        }

        if (outPos.y <= chunk.minY() || outPos.y + 1 >= chunk.maxY()) {
            continue;
        }
        if (!isNaturalHolder(chunk.blockName(kTreasureLocal, outPos.y - 1, kTreasureLocal))
            || !isCover(chunk, outPos.y + 1)) {
            continue;
        }
        return true;
    }

    return false;
}
