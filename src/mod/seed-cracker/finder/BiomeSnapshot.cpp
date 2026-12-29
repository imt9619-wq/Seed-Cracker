#include "BiomeSnapshot.h"

#include "MCStructure.h"
#include "mc/world/level/ChunkBlockPos.h"
#include "mc/world/level/biome/Biome.h"
#include "mc/world/level/block/Block.h"
#include "mc/world/level/dimension/Dimension.h"

BiomeSnapshot BiomeSnapshot::capture(ChunkLoadedEvent& event) {
    BiomeSnapshot snap;
    snap.mPos = event.pos();
    snap.mDimension = static_cast<int>(event.dimension().getDimensionId());
    snap.mMinY = MCStructure::minY(event);
    snap.mMaxY = MCStructure::maxY(event);

    for (int localX = 0; localX < 16; ++localX) {
        for (int localZ = 0; localZ < 16; ++localZ) {
            int surfaceY = snap.mMinY;
            for (int y = snap.mMaxY - 1; y >= snap.mMinY; --y) {
                Block const& block = event.chunk().getBlock(ChunkBlockPos{
                    static_cast<uchar>(localX),
                    ChunkLocalHeight{static_cast<short>(y - snap.mMinY)},
                    static_cast<uchar>(localZ)
                });
                if (!block.isAir()) {
                    surfaceY = y;
                    break;
                }
            }

            Biome const& biome = event.chunk().getBiome(ChunkBlockPos{
                static_cast<uchar>(localX),
                ChunkLocalHeight{static_cast<short>(surfaceY - snap.mMinY)},
                static_cast<uchar>(localZ)
            });

            int const index = columnIndex(localX, localZ);
            snap.mSurfaceY[static_cast<size_t>(index)] = static_cast<short>(surfaceY);
            snap.mSurfaceBiomes[static_cast<size_t>(index)] = biome.mHash->getString();
        }
    }

    return snap;
}

bool BiomeSnapshot::heightRangeOk() const {
    return mMinY >= -128 && mMaxY <= 512 && mMaxY > mMinY + 16;
}

int BiomeSnapshot::surfaceY(int localX, int localZ) const {
    return mSurfaceY[static_cast<size_t>(columnIndex(localX, localZ))];
}

std::string const& BiomeSnapshot::surfaceBiome(int localX, int localZ) const {
    return mSurfaceBiomes[static_cast<size_t>(columnIndex(localX, localZ))];
}
