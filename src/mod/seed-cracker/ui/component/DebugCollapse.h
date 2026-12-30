//
// Created by imt96 on 28/12/2026.
//

#pragma once
#include "ui/Component.h"
#include <atomic>

class DebugCollapse : public Component{
    friend ModUI;
    friend class UiEventHandler;
    std::atomic<int>* structureEnqueueCount = nullptr;
    std::atomic<int>* biomeEnqueueCount = nullptr;
    std::atomic<int>* searchedCount = nullptr;
    std::atomic<int>* cachedBiomesChunksCount = nullptr;
public:
    void render(CrackerEventQueue* queue) override;
};

