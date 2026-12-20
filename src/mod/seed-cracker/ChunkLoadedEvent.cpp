//
// Created by imt96 on 20/12/2026.
//

#include "ChunkLoadedEvent.h"

#include "ll/api/event/Emitter.h"
#include "ll/api/event/EventBus.h"
#include "ll/api/memory/Hook.h"
#include "mc/client/multiplayer/ClientLevel.h"
#include "mc/world/level/dimension/Dimension.h"
#include "structure/MCStructure.h"

#include <unordered_set>

namespace {
std::unordered_set<std::uint64_t> publishedChunks;

std::uint64_t chunkKey(LevelChunk& chunk) {
    ChunkPos const pos = chunk.mPosition;
    const Dimension& dimensionRef = chunk.mDimension;
    int const dimension = dimensionRef.getDimensionId();
    std::uint64_t const key = (static_cast<std::uint64_t>(static_cast<std::uint32_t>(pos.x)) << 32)
        | static_cast<std::uint32_t>(pos.z);
    return key ^ static_cast<std::uint64_t>(static_cast<std::uint32_t>(dimension) + 1u) * 0x9E3779B97F4A7C15ULL;
}

void publishIfBlocksReady(LevelChunk& chunk) {
    if (!MCStructure::blocksReady(chunk)) {
        return;
    }
    if (!publishedChunks.insert(chunkKey(chunk)).second) {
        return;
    }
    Dimension& dimension = chunk.mDimension;
    ll::event::EventBus::getInstance().publish(ChunkLoadedEvent(dimension, chunk));
}
} // namespace

LL_TYPE_INSTANCE_HOOK(
    ChunkLoadedHook,
    ll::memory::HookPriority::Normal,
    Dimension,
    &Dimension::$onChunkLoaded,
    void,
    ChunkSource& source,
    LevelChunk&  chunk
) {
    origin(source, chunk);
    publishIfBlocksReady(chunk);
}

LL_TYPE_INSTANCE_HOOK(
    SubChunkLoadedHook,
    ll::memory::HookPriority::Normal,
    ClientLevel,
    &ClientLevel::$onSubChunkLoaded,
    void,
    ChunkSource& source,
    LevelChunk&  chunk,
    short        absoluteSubChunkIndex,
    bool         subChunkVisibilityChanged
) {
    origin(source, chunk, absoluteSubChunkIndex, subChunkVisibilityChanged);
    publishIfBlocksReady(chunk);
}

static std::unique_ptr<ll::event::EmitterBase> emitterFactory();

namespace {
class ChunkLoadedEventEmitter : public ll::event::Emitter<emitterFactory, ChunkLoadedEvent> {
    ll::memory::HookRegistrar<ChunkLoadedHook, SubChunkLoadedHook> hook;
};
} // namespace

static std::unique_ptr<ll::event::EmitterBase> emitterFactory() {
    return std::make_unique<ChunkLoadedEventEmitter>();
}
