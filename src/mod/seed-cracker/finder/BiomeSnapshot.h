#pragma once

#include "ChunkLoadedEvent.h"
#include "mc/world/level/ChunkPos.h"

#include <array>
#include <string>

// Surface data for the biome finder: the highest non-air block of each column
// and the biome at that block.
class BiomeSnapshot {
public:
    static BiomeSnapshot capture(ChunkLoadedEvent& event);

    [[nodiscard]] bool isOverworld() const { return mDimension == 0; }
    [[nodiscard]] bool heightRangeOk() const;
    [[nodiscard]] ChunkPos pos() const { return mPos; }
    [[nodiscard]] int surfaceY(int localX, int localZ) const;
    [[nodiscard]] std::string const& surfaceBiome(int localX, int localZ) const;

private:
    [[nodiscard]] static int columnIndex(int localX, int localZ) { return localZ * 16 + localX; }

    ChunkPos mPos{};
    int      mDimension = 0;
    short    mMinY = 0;
    short    mMaxY = 0;
    std::array<short, 256>       mSurfaceY{};
    std::array<std::string, 256> mSurfaceBiomes;
};
