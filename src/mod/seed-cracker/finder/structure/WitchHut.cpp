#include "WitchHut.h"

#include <cctype>
#include <string>

namespace {
std::string lowerCopy(std::string value) {
    for (char& ch : value) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return value;
}

bool isSwampBiome(std::string const& biome) {
    std::string const name = lowerCopy(biome);
    return name.find("mangrove") == std::string::npos
        && (name.find("swamp") != std::string::npos || name.find("swampland") != std::string::npos);
}

StructureMatching hutPattern() {
    StructureMatching match;
    match.origin = BlockPos{8, 0, 8};
    match.wiggleMin = 0;
    match.wiggleMax = 1;
    match.mirror = false;
    match.toMatch = {
        {BlockPos{4, 0, 6}, "cauldron"},
        {BlockPos{3, 0, 6}, "crafting_table"},
        {BlockPos{1, 1, 5}, "flower_pot"},
        {BlockPos{1, 0, 2}, "oak_log"},
        {BlockPos{5, 0, 2}, "oak_log"},
    };
    return match;
}
} // namespace

bool WitchHut::findStructureInChunk(ChunkSnapshot const& chunk, BlockPos& outPos) {
    if (!chunk.isOverworld() || !chunk.heightRangeOk()) {
        return false;
    }

    StructureMatching match = hutPattern();
    if (!match.tryGetMatch(chunk, outPos)) {
        return false;
    }

    int const localX = outPos.x - chunk.pos().x * 16;
    int const localZ = outPos.z - chunk.pos().z * 16;
    std::string const biome = chunk.biomeName(localX, outPos.y, localZ);
    if (!biome.empty() && !isSwampBiome(biome) && lowerCopy(biome).find("river") == std::string::npos) {
        return false;
    }
    return true;
}
