//
// Created by imt96 on 20/12/2026.
//

#pragma once

#include "ll/api/event/Event.h"
#include "mc/world/level/ChunkPos.h"
#include "mc/world/level/chunk/LevelChunk.h"

class ChunkLoadedEvent final : public ll::event::Event {
    Dimension&  mDimension;
    LevelChunk& mChunk;

public:
    ChunkLoadedEvent(Dimension& dimension, LevelChunk& chunk)
    : mDimension(dimension),
      mChunk(chunk) {}

    Dimension&  dimension() const { return mDimension; }
    LevelChunk& chunk() const { return mChunk; }
    ChunkPos    pos() const { return mChunk.mPosition; }
};
