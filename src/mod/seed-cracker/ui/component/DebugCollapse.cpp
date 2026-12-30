//
// Created by imt96 on 28/12/2026.
//

#include "DebugCollapse.h"

#include <imgui.h>

void DebugCollapse::render(CrackerEventQueue*) {
    if (ImGui::CollapsingHeader("Debug") &&
        searchedCount != nullptr &&
        structureEnqueueCount != nullptr &&
        biomeEnqueueCount != nullptr &&
        cachedBiomesChunksCount != nullptr) {
        ImGui::Text("Searched chunks: %d", searchedCount->load());
        ImGui::Text("Current enqueued structure chunks: %d", structureEnqueueCount->load());
        ImGui::Text("Current enqueued biome chunks: %d", biomeEnqueueCount->load());
        ImGui::Text("Current cached chunks for biome finder: %d", cachedBiomesChunksCount->load());
    }
}