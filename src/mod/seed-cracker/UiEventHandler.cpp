#include "UiEventHandler.h"

#include "ui/ModUI.h"

UiEventHandler::Event UiEventHandler::handleNewFoundStructure(std::string name, int x, int y, int z) {
    return [name = std::move(name), x, y, z](ModUI& ui) {
        ui.menu_component_.foundStructures_.foundStructures.emplace_back(name, x, y, z);
    };
}

UiEventHandler::Event UiEventHandler::handleNewFoundBiome(std::string name, int x, int y, int z) {
    return [name = std::move(name), x, y, z](ModUI& ui) {
        ui.menu_component_.foundBiomes_.foundBiomes.emplace_back(name, x, y, z);
    };
}


UiEventHandler::Event
UiEventHandler::handleHookDebugInfo(
    std::atomic<int>* structureEnqueueCount,
    std::atomic<int>* biomeEnqueueCount,
    std::atomic<int>* searchedCount,
    std::atomic<int>* cachedBiomesChunks
) {
    return [structureEnqueueCount, biomeEnqueueCount, searchedCount, cachedBiomesChunks](ModUI& ui) {
        ui.menu_component_.debugCollapse_.searchedCount = searchedCount;
        ui.menu_component_.debugCollapse_.structureEnqueueCount = structureEnqueueCount;
        ui.menu_component_.debugCollapse_.biomeEnqueueCount = biomeEnqueueCount;
        ui.menu_component_.debugCollapse_.cachedBiomesChunksCount = cachedBiomesChunks;
    };
}

UiEventHandler::Event UiEventHandler::handleHookFinderDisabled(char const* name, std::atomic<bool>* enabled) {
    return [name, enabled](ModUI& ui) {
        ui.menu_component_.configCollapse_.finders.emplace_back(name, enabled);
    };
}

UiEventHandler::Event UiEventHandler::handleLogging(std::string log, UiLogLevel lvl) {
    return [log = std::move(log), lvl](ModUI& ui) {
        ImVec4 color;
        switch (lvl) {
        case UiLogLevel::Debug:
            color = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
            break;
        case UiLogLevel::Info:
            color = ImVec4(0.4f, 1.0f, 0.5f, 1.0f);
            break;
        case UiLogLevel::Warn:
            color = ImVec4(1.0f, 0.85f, 0.2f, 1.0f);
            break;
        default:
            color = ImVec4(1.0f, 0.3f, 0.3f, 1.0f);
        }
        ui.menu_component_.uiLog_.logs_.emplace_back(color, std::move(log));
    };
}

UiEventHandler::Event UiEventHandler::handleDefaultOpts(
    SearchOpts opts,
    std::vector<AvailableDevice> available_devices
) {
    return [opts, available_devices = std::move(available_devices)](ModUI& ui) {
        ui.menu_component_.searcherConfig_.defaultOpts = opts;
        ui.menu_component_.searcherConfig_.currentOpts = opts;
        ui.menu_component_.searcherConfig_.available_devices_ = available_devices;
    };
}

UiEventHandler::Event UiEventHandler::handleNewSuccessfulSeedResult(uint64_t seed) {
    return [seed](ModUI& ui) {
        ui.menu_component_.foundSeed_ = seed;
        ui.menu_component_.hasFoundSeed_ = true;
    };
}