//
// Created by imt96 on 28/12/2026.
//

#include "Menu.h"

#include <format>
#include <imgui.h>

void Menu::render(CrackerEventQueue* queue) {
    ImGui::Text("Press Insert to hide this menu.");
    if (hasFoundSeed_) {
        ImGui::Text("Found seed: %lld", static_cast<long long>(static_cast<int64_t>(foundSeed_)));
    }
    debugCollapse_.render(queue);
    configCollapse_.render(queue);
    searcherConfig_.render(queue);
    foundStructures_.render(queue);
    foundBiomes_.render(queue);
    uiLog_.render(queue);
}
