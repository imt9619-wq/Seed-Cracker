//
// Created by imt96 on 20/12/2026.
//

#pragma once

#include "ChunkLoadedEvent.h"
#include "ChunkSnapshot.h"

#include "mc/world/level/BlockPos.h"

#include <atomic>
#include <initializer_list>
#include <string>
#include <string_view>
#include <vector>

// offset is the chunk-local block position when wiggle is 0.
// origin is the chunk-local position reported for that same placement.
// wiggle slides both across the chunk. mirror checks the X/Z reflections.
struct StructureMatching {
    struct Matching {
        BlockPos offset;
        std::string name{};
    };
    std::vector<Matching> toMatch;
    BlockPos origin;
    int wiggleMin = 0;
    int wiggleMax = 1;
    int fixedDir = false;
    bool tryGetMatch(ChunkSnapshot const& chunk, BlockPos& outPos) const;
};

class MCStructure {
public:
    std::atomic<bool> disabled{false};
    [[nodiscard]] bool getDisabled() const { return disabled.load(std::memory_order_relaxed); }
    void setDisabled(bool const setTo) { disabled.store(setTo, std::memory_order_relaxed); }
    virtual bool findStructureInChunkWhenEnabled(ChunkSnapshot const& chunk, BlockPos& outPos);
    virtual bool findStructureInChunk(ChunkSnapshot const& chunk, BlockPos& outPos) = 0;
    [[nodiscard]] virtual char const* name() const = 0;
    virtual ~MCStructure();

    static bool blocksReady(LevelChunk& chunk);
    static bool heightRangeOk(ChunkLoadedEvent const& event);
    static short minY(ChunkLoadedEvent const& event);
    static short maxY(ChunkLoadedEvent const& event);
    static bool isBlockName(std::string_view typeName, std::string_view id);
    static bool isAnyBlockName(std::string_view typeName, std::initializer_list<std::string_view> ids);
};
