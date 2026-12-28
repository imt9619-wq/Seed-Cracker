//
// Created by imt96 on 28/12/2026.
//

#pragma once
#include "ui/Component.h"
#include <map>
#include <atomic>

class FinderCollapse : public Component{
    friend ModUI;
    friend class UiEventHandler;
    std::map<char const*, std::atomic<bool>*> finders;
public:
    void render(FinderEventQueue* queue) override;
};

