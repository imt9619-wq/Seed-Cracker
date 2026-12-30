//
// Created by imt96 on 28/12/2026.
//

#pragma once
#include "ui/Component.h"
#include <vector>
#include <tuple>
#include <atomic>

class FinderCollapse : public Component{
    friend ModUI;
    friend class UiEventHandler;
    std::vector<std::tuple<char const*, std::atomic<bool>*>> finders;
public:
    void render(CrackerEventQueue* queue) override;
};

