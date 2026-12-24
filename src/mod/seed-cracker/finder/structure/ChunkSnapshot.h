#pragma once

#include "../ChunkLoadedEvent.h"
#include "mc/world/level/BlockPos.h"
#include "mc/world/level/ChunkPos.h"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

class ChunkSnapshot {
public:
    static ChunkSnapshot capture(ChunkLoadedEvent& event);

    [[nodiscard]] bool isOverworld() const { return mDimension == 0; }
    [[nodiscard]] bool heightRangeOk() const;
    [[nodiscard]] short minY() const { return mMinY; }
    [[nodiscard]] short maxY() const { return mMaxY; }
    [[nodiscard]] ChunkPos pos() const { return mPos; }
    [[nodiscard]] int dimension() const { return mDimension; }

    [[nodiscard]] static bool inChunk(int localX, int localZ);
    [[nodiscard]] std::string const& blockName(int localX, int y, int localZ) const;
    [[nodiscard]] bool isAir(int localX, int y, int localZ) const;
    [[nodiscard]] bool isChest(int localX, int y, int localZ) const;
    [[nodiscard]] bool isLever(int localX, int y, int localZ) const;
    [[nodiscard]] std::string biomeName(int localX, int y, int localZ) const;
    [[nodiscard]] BlockPos worldPos(int localX, int y, int localZ) const;

private:
    struct Cell {
        std::uint16_t name = 0;
        std::uint8_t  flags = 0;
    };

    static constexpr std::uint8_t kAir   = 1;
    static constexpr std::uint8_t kChest = 2;
    static constexpr std::uint8_t kLever = 4;

    [[nodiscard]] int index(int localX, int y, int localZ) const;
    [[nodiscard]] static int biomeKey(int localX, int y, int localZ);

    ChunkPos mPos{};
    int      mDimension = 0;
    short    mMinY = 0;
    short    mMaxY = 0;
    std::vector<std::string> mPalette;
    std::vector<Cell>        mCells;
    std::unordered_map<int, std::string> mBiomes;
};
