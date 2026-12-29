//
// Created by imt96 on 28/12/2026.
//

#include "DebugCollapse.h"

#include <imgui.h>

void DebugCollapse::render(FinderEventQueue*) {
    if (ImGui::CollapsingHeader("Debug") &&
        searchedCount != nullptr &&
        enqueueCount != nullptr && 
        cachedBiomesChunksCount != nullptr) {
        ImGui::Text("Searched chunks: %d", searchedCount->load());
        ImGui::Text("Current enqueued chunks: %d", enqueueCount->load());
        ImGui::Text("Current cached chunks for biome finder: %d", cachedBiomesChunksCount->load());
    }
}