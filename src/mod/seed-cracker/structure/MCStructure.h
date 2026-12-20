//
// Created by imt96 on 20/12/2026.
//

#pragma once

#include "../ChunkLoadedEvent.h"
#include "ChunkSnapshot.h"

#include "mc/world/level/BlockPos.h"

#include <initializer_list>
#include <string_view>

class MCStructure {
public:
    virtual bool findStructureInChunk(ChunkSnapshot const& chunk, BlockPos& outPos) = 0;
    virtual char const* name() const                                               = 0;
    virtual ~MCStructure();

    static bool blocksReady(LevelChunk& chunk);
    static bool heightRangeOk(ChunkLoadedEvent const& event);
    static short minY(ChunkLoadedEvent const& event);
    static short maxY(ChunkLoadedEvent const& event);
    static bool isBlockName(std::string_view typeName, std::string_view id);
    static bool isAnyBlockName(std::string_view typeName, std::initializer_list<std::string_view> ids);
};
