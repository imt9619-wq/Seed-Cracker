#pragma once

#include <cstdint>
#include <string>
#include <thread>
#include <vector>

struct AvailableDevice {
    int deviceID = -1;
    std::string deviceName;
    std::string devicePlatform;
};

struct SearchOpts {
    int deviceToUse = -1;
    uint64_t l32WorkSize = 1u << 26;
    size_t l32MaxMatches = 1u << 12;
    size_t h32ComputeThreads = std::thread::hardware_concurrency();
    int mc = 0;
    bool large = false;
};
