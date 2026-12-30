//
// Created by imt96 on 28/12/2026.
//

#pragma once
#include "ui/Component.h"
#include <string>
#include <vector>
#include <tuple>

class FoundStructureCollapse : public Component {
    friend ModUI;
    friend class UiEventHandler;
    std::vector<std::tuple<std::string, int, int, int>> foundStructures;
public:
    void render(CrackerEventQueue* queue) override;
};

