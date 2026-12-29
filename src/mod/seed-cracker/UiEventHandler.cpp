#include "UiEventHandler.h"

#include "ui/ModUI.h"

UiEventHandler::Event UiEventHandler::handleNewFoundStructure(char const* name, int x, int y, int z) {
    return [name, x, y, z](ModUI& ui) {
        ui.menu_component_.foundStructures_.foundStructures.emplace_back(name, x, y, z);
    };
}

UiEventHandler::Event UiEventHandler::handleNewFoundBiome(char const* name, int x, int y, int z) {
    return [name, x, y, z](ModUI& ui) {
        ui.menu_component_.foundBiomes_.foundBiomes.emplace_back(name, x, y, z);
    };
}


UiEventHandler::Event
UiEventHandler::handleHookDebugInfo(std::atomic<int>* enqueueCount, std::atomic<int>* searchedCount, std::atomic<int>* cachedBiomesChunks) {
    return [enqueueCount, searchedCount, cachedBiomesChunks](ModUI& ui) {
        ui.menu_component_.debugCollapse_.searchedCount = searchedCount;
        ui.menu_component_.debugCollapse_.enqueueCount = enqueueCount;
        ui.menu_component_.debugCollapse_.cachedBiomesChunksCount = cachedBiomesChunks;
    };
}

UiEventHandler::Event UiEventHandler::handleHookFinderDisabled(char const* name, std::atomic<bool>* enabled) {
    return [name, enabled](ModUI& ui) {
        ui.menu_component_.configCollapse_.finders.emplace_back(name, enabled);
    };
}