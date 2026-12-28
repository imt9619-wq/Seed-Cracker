//
// Created by imt96 on 28/12/2026.
//

#pragma once
#include "DebugCollapse.h"
#include "FinderCollapse.h"
#include "FoundStructureDropDown.h"
#include "ui/Component.h"

class MenuComponent: public Component {
    friend ModUI;
    friend class UiEventHandler;
    FoundStructureDropDown foundDropDown_;
    FinderCollapse configCollapse_;
    DebugCollapse debugCollapse_;
public:
    void render(FinderEventQueue* queue) override;
};
