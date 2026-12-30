//
// Created by imt96 on 28/12/2026.
//

#include "FinderCollapse.h"

#include <format>
#include <imgui.h>

void FinderCollapse::render(CrackerEventQueue*) {
    if (ImGui::CollapsingHeader(std::format("Finder ({})", finders.size()).c_str())) {
        for (auto& [finder, disable] : finders) {
            bool newEnabled = !disable->load();
            ImGui::Checkbox(finder, &newEnabled);
            disable->store(!newEnabled, std::memory_order_relaxed);
        }
    }
}