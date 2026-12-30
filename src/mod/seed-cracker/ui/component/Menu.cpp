//
// Created by imt96 on 28/12/2026.
//

#include "Menu.h"
#include <imgui.h>

void Menu::render(CrackerEventQueue* queue) {
    ImGui::Text("Press Insert to hide this menu.");
    debugCollapse_.render(queue);
    configCollapse_.render(queue);
    foundStructures_.render(queue);
    foundBiomes_.render(queue);
    uiLog_.render(queue);
}