//
// Created by imt96 on 28/12/2026.
//

#pragma once
#include "FinderEventHandler.h"

class ModUI;

class Component {
public:
    virtual ~Component() = default;
    virtual void render(FinderEventQueue* queue) = 0;
};

