//
// Created by imt96 on 01/01/2027.
//

#include "SearcherConfigMenu.h"

#include <cstdint>
#include <format>
#include <imgui.h>
#include <string>

void SearcherConfigMenu::render(CrackerEventQueue* queue) {
    if (!ImGui::CollapsingHeader("Seed Search")) {
        return;
    }

    std::string preview = "Default device";
    if (currentOpts.deviceToUse >= 0) {
        for (AvailableDevice const& device : available_devices_) {
            if (device.deviceID == currentOpts.deviceToUse) {
                preview = std::format("{} ({})", device.deviceName, device.devicePlatform);
                break;
            }
        }
    }

    if (ImGui::BeginCombo("OpenCL device", preview.c_str())) {
        if (ImGui::Selectable("Default device", currentOpts.deviceToUse < 0)) {
            currentOpts.deviceToUse = -1;
        }
        for (AvailableDevice const& device : available_devices_) {
            bool const selected = currentOpts.deviceToUse == device.deviceID;
            std::string const label = std::format("{} ({})", device.deviceName, device.devicePlatform);
            if (ImGui::Selectable(label.c_str(), selected)) {
                currentOpts.deviceToUse = device.deviceID;
            }
        }
        ImGui::EndCombo();
    }

    ImGui::InputScalar("Lower 32 work size", ImGuiDataType_U64, &currentOpts.l32WorkSize);
    auto maxMatches = static_cast<uint64_t>(currentOpts.l32MaxMatches);
    if (ImGui::InputScalar("Lower 32 max matches", ImGuiDataType_U64, &maxMatches)) {
        currentOpts.l32MaxMatches = static_cast<size_t>(maxMatches);
    }
    auto computeThreads = static_cast<uint64_t>(currentOpts.h32ComputeThreads);
    if (ImGui::InputScalar("Upper 32 threads", ImGuiDataType_U64, &computeThreads)) {
        currentOpts.h32ComputeThreads = static_cast<size_t>(computeThreads);
    }
    ImGui::InputInt("Minecraft version", &currentOpts.mc);
    ImGui::Checkbox("Large biomes", &currentOpts.large);

    if (ImGui::Button("Reset")) {
        currentOpts = defaultOpts;
    }
    ImGui::SameLine();
    if (ImGui::Button("Start seed search") && queue != nullptr) {
        queue->enqueue(CrackerEventHandler::handleStartSeedSearch(currentOpts));
    }
}
