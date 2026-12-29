#pragma once

#include <blockingconcurrentqueue.h>

#include <functional>

class ModUI;

// Each event is a static method that returns a lambda taking ModUI&.
// Define those methods in UiEventHandler.cpp so the lambda can use
// ModUI's private members.
class UiEventHandler {
public:
    using Event = std::function<void(ModUI&)>;
    static Event handleNewFoundStructure(char const* name, int x, int y, int z);
    static Event handleNewFoundBiome(char const* name, int x, int y, int z);
    static Event handleHookDebugInfo(std::atomic<int>* enqueueCount, std::atomic<int>* searchedCount, std::atomic<int>* cachedBiomesChunks);
    static Event handleHookFinderDisabled(char const* name, std::atomic<bool>* enabled);
};

using UiEventQueue = moodycamel::BlockingConcurrentQueue<UiEventHandler::Event>;
