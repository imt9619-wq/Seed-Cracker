//
// Created by imt96 on 30/12/2026.
//

#include "UiLog.h"

#include <imgui.h>

void UiLog::render(CrackerEventQueue*) {
    if (ImGui::BeginChild("Log", ImVec2(0, 200), ImGuiChildFlags_Borders,
                          ImGuiWindowFlags_HorizontalScrollbar)) {
        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>(logs_.size()));
        while (clipper.Step()) {
            for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i)
                ImGui::TextColored(logs_[i].color, "%s", logs_[i].text.c_str());
        }
        if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
            ImGui::SetScrollHereY(1.0f);
    }
    ImGui::EndChild();
}