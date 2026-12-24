#include "ChunkSnapshot.h"

#include "MCStructure.h"
#include "mc/world/level/ChunkBlockPos.h"
#include "mc/world/level/biome/Biome.h"
#include "mc/world/level/block/Block.h"
#include "mc/world/level/block/BlockType.h"
#include "mc/world/level/dimension/Dimension.h"

namespace {
std::uint16_t internName(std::vector<std::string>& palette, std::string const& name) {
    for (std::uint16_t i = 0; i < palette.size(); ++i) {
        if (palette[i] == name) {
            return i;
        }
    }
    palette.push_back(name);
    return static_cast<std::uint16_t>(palette.size() - 1);
}

std::string readBiome(ChunkLoadedEvent& event, int localX, int y, int localZ) {
    short const localHeight = static_cast<short>(y - MCStructure::minY(event));
    Biome const& biome = event.chunk().getBiome(ChunkBlockPos{
        static_cast<uchar>(localX),
        ChunkLocalHeight{localHeight},
        static_cast<uchar>(localZ)
    });
    return biome.mHash->getString();
}
} // namespace

ChunkSnapshot ChunkSnapshot::capture(ChunkLoadedEvent& event) {
    ChunkSnapshot snap;
    snap.mPos = event.pos();
    snap.mDimension = static_cast<int>(event.dimension().getDimensionId());
    snap.mMinY = MCStructure::minY(event);
    snap.mMaxY = MCStructure::maxY(event);
    snap.mPalette.emplace_back("minecraft:air");

    int const height = snap.mMaxY - snap.mMinY;
    snap.mCells.resize(static_cast<size_t>(16 * height * 16));

    for (int localX = 0; localX < 16; ++localX) {
        for (int localZ = 0; localZ < 16; ++localZ) {
            for (int y = snap.mMinY; y < snap.mMaxY; ++y) {
                short const localHeight = static_cast<short>(y - snap.mMinY);
                Block const& block = event.chunk().getBlock(ChunkBlockPos{
                    static_cast<uchar>(localX),
                    ChunkLocalHeight{localHeight},
                    static_cast<uchar>(localZ)
                });

                Cell cell;
                cell.name = internName(snap.mPalette, block.getTypeName());
                if (block.isAir()) {
                    cell.flags |= kAir;
                }
                if (block.getBlockType().isChestBlock()) {
                    cell.flags |= kChest;
                }
                if (block.getBlockType().isLeverBlock()) {
                    cell.flags |= kLever;
                }
                snap.mCells[static_cast<size_t>(snap.index(localX, y, localZ))] = cell;

                bool const treasureColumn = localX == 8 && localZ == 8;
                bool const cauldron = block.getTypeName().find("cauldron") != std::string::npos;
                if (treasureColumn || cauldron) {
                    snap.mBiomes.emplace(biomeKey(localX, y, localZ), readBiome(event, localX, y, localZ));
                }
            }
        }
    }

    return snap;
}

bool ChunkSnapshot::heightRangeOk() const {
    return mMinY >= -128 && mMaxY <= 512 && mMaxY > mMinY + 16;
}

bool ChunkSnapshot::inChunk(int localX, int localZ) {
    return localX >= 0 && localX < 16 && localZ >= 0 && localZ < 16;
}

int ChunkSnapshot::index(int localX, int y, int localZ) const {
    return ((y - mMinY) * 16 + localZ) * 16 + localX;
}

int ChunkSnapshot::biomeKey(int localX, int y, int localZ) {
    return (y << 8) | (localX << 4) | localZ;
}

std::string const& ChunkSnapshot::blockName(int localX, int y, int localZ) const {
    static std::string const missing;
    if (!inChunk(localX, localZ) || y < mMinY || y >= mMaxY || mPalette.empty()) {
        return missing;
    }
    return mPalette[mCells[static_cast<size_t>(index(localX, y, localZ))].name];
}

bool ChunkSnapshot::isAir(int localX, int y, int localZ) const {
    if (!inChunk(localX, localZ) || y < mMinY || y >= mMaxY) {
        return false;
    }
    return (mCells[static_cast<size_t>(index(localX, y, localZ))].flags & kAir) != 0;
}

bool ChunkSnapshot::isChest(int localX, int y, int localZ) const {
    if (!inChunk(localX, localZ) || y < mMinY || y >= mMaxY) {
        return false;
    }
    Cell const& cell = mCells[static_cast<size_t>(index(localX, y, localZ))];
    return (cell.flags & kChest) != 0 || mPalette[cell.name].find("chest") != std::string::npos;
}

bool ChunkSnapshot::isLever(int localX, int y, int localZ) const {
    if (!inChunk(localX, localZ) || y < mMinY || y >= mMaxY) {
        return false;
    }
    return (mCells[static_cast<size_t>(index(localX, y, localZ))].flags & kLever) != 0;
}

std::string ChunkSnapshot::biomeName(int localX, int y, int localZ) const {
    auto const it = mBiomes.find(biomeKey(localX, y, localZ));
    if (it == mBiomes.end()) {
        return {};
    }
    return it->second;
}

BlockPos ChunkSnapshot::worldPos(int localX, int y, int localZ) const {
    return BlockPos{mPos.x * 16 + localX, y, mPos.z * 16 + localZ};
}
