//
// Created by imt96 on 29/12/2026.
//

#include "FoundBiomeCollapse.h"
#include <imgui.h>

void FoundBiomeCollapse::render(CrackerEventQueue*) {
    std::string const label = std::format("Found Biomes ({})###biome", foundBiomes.size());
    if (ImGui::CollapsingHeader(label.c_str())) {
        for (auto const& [name, x, y, z] : foundBiomes) {
            ImGui::Selectable(std::format("{} ({}, {}, {})", name, x, y, z).c_str());
        }
        if (foundBiomes.empty()) {
            ImGui::Text("No biomes have been found yet.");
        }
    }
}