//
// Created by imt96 on 28/12/2026.
//

#include "FoundStructureCollapse.h"

#include <format>
#include <imgui.h>

void FoundStructureCollapse::render(CrackerEventQueue*) {
    std::string const label = std::format("Found Structures ({})###structure", foundStructures.size());
    if (ImGui::CollapsingHeader(label.c_str())) {
        for (auto const& [name, x, y, z] : foundStructures) {
            ImGui::Selectable(std::format("{} ({}, {}, {})", name, x, y, z).c_str());
        }
        if (foundStructures.empty()) {
            ImGui::Text("No structures have been found yet.");
        }
    }
}