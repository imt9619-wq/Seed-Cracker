//
// Created by imt96 on 28/12/2026.
//

#include "MenuComponent.h"
#include <imgui.h>

void MenuComponent::render(FinderEventQueue* queue) {
    ImGui::Text("Press Insert to hide this menu.");
    debugCollapse_.render(queue);
    configCollapse_.render(queue);
    foundDropDown_.render(queue);
}