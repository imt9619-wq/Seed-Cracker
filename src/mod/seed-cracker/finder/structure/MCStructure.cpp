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

short MCStructure::minY(ChunkLoadedEvent const& event) {
    return event.dimension().mHeightRange->mMin;
}

short MCStructure::maxY(ChunkLoadedEvent const& event) {
    return event.dimension().mHeightRange->mMax;
}

bool MCStructure::isBlockName(std::string_view typeName, std::string_view id) {
    if (typeName == id) {
        return true;
    }
    if (typeName.size() > id.size() && typeName.ends_with(id)) {
        return typeName[typeName.size() - id.size() - 1] == ':';
    }
    return false;
}

bool MCStructure::isAnyBlockName(std::string_view typeName, std::initializer_list<std::string_view> ids) {
    for (std::string_view id : ids) {
        if (isBlockName(typeName, id)) {
            return true;
        }
    }
    return false;
}



namespace {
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

int placeAxis(int local, bool flip) {
    return flip ? 15 - local : local;
}

bool insideChunk(ChunkSnapshot const& chunk, int localX, int y, int localZ) {
    return ChunkSnapshot::inChunk(localX, localZ) && y >= chunk.minY() && y < chunk.maxY();
}

bool afterPosition(BlockPos const& pos, BlockPos const& after) {
    if (pos.x != after.x) {
        return pos.x > after.x;
    }
    if (pos.z != after.z) {
        return pos.z > after.z;
    }
    return pos.y > after.y;
}
} // namespace

bool StructureMatching::tryGetMatch(ChunkSnapshot const& chunk, BlockPos& outPos, BlockPos const* after) const {
    if (!chunk.heightRangeOk() || toMatch.empty() || wiggleMax <= wiggleMin) {
        return false;
    }

    short const yMin = chunk.minY();
    short const yMax = chunk.maxY();
    bool flips[4][2] = {{false, false}, {true, false}, {false, true}, {true, true}};
    if (startDir > 4){
        return false;
    }
    if (startDir >= 0){
        std::swap(flips[0], flips[startDir]);
    }
    int const flipCount = mirror ? 4 : 1;

    for (int wiggleX = wiggleMin; wiggleX < wiggleMax; ++wiggleX) {
        for (int wiggleZ = wiggleMin; wiggleZ < wiggleMax; ++wiggleZ) {
            for (int flipIndex = 0; flipIndex < flipCount; ++flipIndex) {
                bool const xFlip = flips[flipIndex][0];
                bool const zFlip = flips[flipIndex][1];
                int const originX = placeAxis(origin.x + wiggleX, xFlip);
                int const originZ = placeAxis(origin.z + wiggleZ, zFlip);

                for (int cy = yMin; cy < yMax; ++cy) {
                    int const originY = origin.y + cy;
                    if (originY < yMin || originY >= yMax) {
                        continue;
                    }

                    BlockPos const candidate = chunk.worldPos(originX, originY, originZ);
                    if (after != nullptr && !afterPosition(candidate, *after)) {
                        continue;
                    }

                    bool matched = true;
                    for (Matching const& entry : toMatch) {
                        int const x = placeAxis(entry.offset.x + wiggleX, xFlip);
                        int const y = entry.offset.y + cy;
                        int const z = placeAxis(entry.offset.z + wiggleZ, zFlip);
                        if (!insideChunk(chunk, x, y, z) || !nameMatches(chunk.blockName(x, y, z), entry.name)) {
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
                if (startDir >= 0) {
                    break;
                }
            }
        }
    }

    return false;
}
