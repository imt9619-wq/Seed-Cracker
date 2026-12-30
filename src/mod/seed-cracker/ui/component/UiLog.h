//
// Created by imt96 on 30/12/2026.
//

#pragma once
#include "ui/Component.h"

#include <imgui.h>
#include <string>
#include <vector>

class UiLog : public Component {
    struct LogLine {
        ImVec4 color;
        std::string text;
    };
    friend ModUI;
    friend class UiEventHandler;
    std::vector<LogLine> logs_;
public:
    void render(CrackerEventQueue* queue) override;
};