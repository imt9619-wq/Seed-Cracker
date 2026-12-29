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

} // namespace

bool WitchHut::findStructureInChunk(ChunkSnapshot const& chunk, MC::BlockPos& outPos) {
    if (!chunk.isOverworld() || !chunk.heightRangeOk()) {
        return false;
    }

    if (!hutPattern.tryGetMatch(chunk, outPos)) {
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
