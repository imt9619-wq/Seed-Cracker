//
// Created by imt96 on 20/12/2026.
//

#include "MCStructure.h"
#include "mc/world/level/biome/Biome.h"
#include "mc/world/level/chunk/SubChunk.h"
#include "mc/world/level/dimension/Dimension.h"

MCStructure::~MCStructure() = default;

bool MCStructure::heightRangeOk(ChunkLoadedEvent const& event) {
    short const yMin = minY(event);
    short const yMax = maxY(event);
    return yMin >= -128 && yMax <= 512 && yMax > yMin + 16;
}

bool MCStructure::blocksReady(LevelChunk& chunk) {
    if (chunk.mClientNeedsToRequestSubChunks) {
        return false;
    }
    if (chunk.mSubChunks->empty()) {
        return false;
    }
    for (SubChunk const& subChunk : *chunk.mSubChunks) {
        if (subChunk.isPlaceHolderSubChunk()) {
            return false;
        }
        auto const state = static_cast<SubChunk::SubChunkState>(subChunk.mSubChunkState);
        if (state == SubChunk::SubChunkState::NeedsRequest
            || state == SubChunk::SubChunkState::ReceivedResponseFromServer
            || state == SubChunk::SubChunkState::ProcessingSubChunk
            || state == SubChunk::SubChunkState::WaitingForCacheResponse) {
            return false;
        }
        if (subChunk.mBlocksReadPtr[0] == nullptr) {
            return false;
        }
    }
    return true;
}

bool MCStructure::findStructureInChunkWhenEnabled(ChunkSnapshot const& chunk, MC::BlockPos& outPos) {
    if (disabled.load(std::memory_order_relaxed)) {
        return false;
    }
    return findStructureInChunk(chunk, outPos);
}

short MCStructure::minY(ChunkLoadedEvent const& event) {
    return event.dimension().mHeightRange->mMin;
}

short MCStructure::maxY(ChunkLoadedEvent const& event) {
    return event.dimension().mHeightRange->mMax;
}

bool MCStructure::isBlockName(const std::string_view typeName, const std::string_view id) {
    if (typeName == id) {
        return true;
    }
    if (typeName.size() > id.size() && typeName.ends_with(id)) {
        return typeName[typeName.size() - id.size() - 1] == ':';
    }
    return false;
}

bool MCStructure::isAnyBlockName(const std::string_view typeName, const std::initializer_list<std::string_view> ids) {
    for (const std::string_view id : ids) {
        if (isBlockName(typeName, id)) {
            return true;
        }
    }
    return false;
}

bool nameMatches(std::string const& actual, std::string const& expected) {
    if (expected == "cauldron") {
        return actual.find("cauldron") != std::string::npos;
    }
    if (expected == "tripwire_hook") {
        return MCStructure::isAnyBlockName(actual, {"tripwire_hook", "trip_wire_hook"});
    }
    if (expected == "flower_pot") {
        return actual.find("flower_pot") != std::string::npos || actual.find("potted_") != std::string::npos;
    }
    if (expected == "chest") {
        return actual.find("chest") != std::string::npos;
    }
    return MCStructure::isBlockName(actual, expected);
}

namespace {
void rotate(int& x, int& z, const int rotateCount) {
    int temp;
    switch (rotateCount) {
    case 0:
        return;
    case 1:
        temp = z;
        z = x;
        x = 15-temp;
        return;
    case 2:
        x = 15-x;
        z = 15-z;
        return;
    default:
        temp = x;
        x = z;
        z = 15-temp;
    }
}

} // namespace

bool StructureMatching::tryGetMatch(ChunkSnapshot const& chunk, MC::BlockPos& outPos) const {
    if (!chunk.heightRangeOk() || toMatch.empty() || wiggleMax <= wiggleMin) {
        return false;
    }

    short const yMin = chunk.minY();
    short const yMax = chunk.maxY();
    for (int wiggleX = wiggleMin; wiggleX < wiggleMax; ++wiggleX) {
        for (int wiggleZ = wiggleMin; wiggleZ < wiggleMax; ++wiggleZ) {
            constexpr int rotateCount = 4;
            int originX = origin.x + wiggleX;
            int originZ = origin.z + wiggleZ;
            for (int i = 0; i < rotateCount; ++i) {
                for (int cy = yMin; cy < yMax; ++cy) {
                    int const originY = origin.y + cy;
                    if (originY < yMin || originY >= yMax) {
                        continue;
                    }

                    const BlockPos candidate = chunk.worldPos(originX, originY, originZ);
                    bool matched = true;
                    for (const auto& [offset, name] : toMatch) {
                        int x = offset.x + wiggleX;
                        int z = offset.z + wiggleZ;
                        rotate(x, z, i);
                        if (int const y = offset.y + cy; !nameMatches(chunk.blockName(x, y, z), name)) {
                            matched = false;
                            break;
                        }
                    }
                    if (!matched) {
                        continue;
                    }

                    outPos = candidate;
                    return true;
                }
                if (fixedDir) {
                    break;
                }
                rotate(originX, originZ, 1);
            }
        }
    }

    return false;
}
