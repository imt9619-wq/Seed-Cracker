//
// Created by imt96 on 28/12/2026.
//

#pragma once
#include "ui/Component.h"
#include <vector>
#include <tuple>

class FoundStructureDropDown : public Component {
    friend ModUI;
    friend class UiEventHandler;
    std::vector<std::tuple<const char*, int, int, int>> foundStructures;
public:
    void render(FinderEventQueue* queue) override;
};

