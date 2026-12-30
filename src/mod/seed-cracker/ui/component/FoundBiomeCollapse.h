//
// Created by imt96 on 29/12/2026.
//

#pragma once
#include "ui/Component.h"
#include <string>
#include <vector>
#include <tuple>

class FoundBiomeCollapse : public Component {
    friend ModUI;
    friend class UiEventHandler;
    std::vector<std::tuple<std::string, int, int, int>> foundBiomes;
public:
    void render(CrackerEventQueue* queue) override;
};

