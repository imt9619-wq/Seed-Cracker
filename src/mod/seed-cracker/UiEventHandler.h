#pragma once

#include "SearchTypes.h"

#include <atomic>
#include <blockingconcurrentqueue.h>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

class ModUI;

enum class UiLogLevel {
    Debug = 0,
    Info = 1,
    Warn = 2,
    Error = 3
};

// Each event is a static method that returns a lambda taking ModUI&.
// Define those methods in UiEventHandler.cpp so the lambda can use
// ModUI's private members.
class UiEventHandler {
public:
    using Event = std::function<void(ModUI&)>;
    static Event handleNewFoundStructure(std::string name, int x, int y, int z);
    static Event handleNewFoundBiome(std::string name, int x, int y, int z);
    static Event handleHookDebugInfo(
        std::atomic<int>* structureEnqueueCount,
        std::atomic<int>* biomeEnqueueCount,
        std::atomic<int>* searchedCount,
        std::atomic<int>* cachedBiomesChunks
    );
    static Event handleHookFinderDisabled(char const* name, std::atomic<bool>* enabled);
    static Event handleLogging(std::string log, UiLogLevel lvl = UiLogLevel::Info);
    static Event handleDefaultOpts(SearchOpts opts, std::vector<AvailableDevice> available_devices);
    static Event handleNewSuccessfulSeedResult(uint64_t seed);
};

using UiEventQueue = moodycamel::BlockingConcurrentQueue<UiEventHandler::Event>;
