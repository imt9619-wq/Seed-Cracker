//
// Created by imt96 on 28/12/2026.
//

#include "FoundStructureDropDown.h"

#include <imgui.h>
#include <format>

void FoundStructureDropDown::render(FinderEventQueue*) {
    std::string const label = std::format("Found Structures ({})###found", foundStructures.size());
    if (ImGui::CollapsingHeader(label.c_str(), ImGuiTreeNodeFlags_DefaultOpen)) {
        for (auto const& [name, x, y, z] : foundStructures) {
            ImGui::Selectable(std::format("{} ({}, {}, {})", name, x, y, z).c_str());
        }
        if (foundStructures.empty()) {
            ImGui::Text("No structures have been found yet.");
        }
    }
}