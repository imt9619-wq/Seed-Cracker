#pragma once

#include "MergedQueue.h"

#include <functional>

class SeedCracker;

// Each event is a static method that returns a lambda taking StructureFinder&.
// Define those methods in FinderEventHandler.cpp so the lambda can use
// StructureFinder's private members.
class CrackerEventHandler {
public:
    using Event = std::function<void(SeedCracker&)>;
};

using CrackerEventQueue = MergedBlockingConcurrentQueue<CrackerEventHandler::Event>;
