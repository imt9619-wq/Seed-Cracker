//
// Created by imt96 on 20/12/2026.
//

#include "MCStructure.h"

#include "mc/world/level/ChunkBlockPos.h"
#include "mc/world/level/biome/Biome.h"
#include "mc/world/level/block/BlockType.h"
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
