#pragma once

#include <blockingconcurrentqueue.h>

#include <functional>

class StructureFinder;

// Each event is a static method that returns a lambda taking StructureFinder&.
// Define those methods in FinderEventHandler.cpp so the lambda can use
// StructureFinder's private members.
class FinderEventHandler {
public:
    using Event = std::function<void(StructureFinder&)>;
};

using FinderEventQueue = moodycamel::BlockingConcurrentQueue<FinderEventHandler::Event>;
