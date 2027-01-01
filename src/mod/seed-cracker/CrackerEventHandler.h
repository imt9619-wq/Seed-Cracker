#pragma once

#include "MergedQueue.h"
#include "SearchTypes.h"

#include <functional>

class SeedCracker;

// Each event is a static method that returns a lambda taking SeedCracker&.
// Define those methods in CrackerEventHandler.cpp so the lambda can use
// SeedCracker's private members.
class CrackerEventHandler {
public:
    using Event = std::function<void(SeedCracker&)>;
    static Event handleStartSeedSearch(SearchOpts opts);
    static Event handleRestartFinders();
};

using CrackerEventQueue = MergedBlockingConcurrentQueue<CrackerEventHandler::Event>;
