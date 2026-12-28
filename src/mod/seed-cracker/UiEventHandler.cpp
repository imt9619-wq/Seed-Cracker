#include "UiEventHandler.h"

#include "ui/ModUI.h"

UiEventHandler::Event UiEventHandler::handleNewFoundStructure(char const* name, int x, int y, int z) {
    return [name, x, y, z](ModUI& ui) {
        ui.menu_component_.foundDropDown_.foundStructures.emplace_back(name, x, y, z);
    };
}

UiEventHandler::Event
UiEventHandler::handleHookDebugInfo(std::atomic<int>* enqueueCount, std::atomic<int>* searchedCount) {
    return [enqueueCount, searchedCount](ModUI& ui) {
        ui.menu_component_.debugCollapse_.searchedCount = searchedCount;
        ui.menu_component_.debugCollapse_.enqueueCount = enqueueCount;
    };
}

UiEventHandler::Event UiEventHandler::handleHookFinderDisabled(char const* name, std::atomic<bool>* enabled) {
    return [name, enabled](ModUI& ui) {
        ui.menu_component_.configCollapse_.finders.insert_or_assign(name, enabled);
    };
}