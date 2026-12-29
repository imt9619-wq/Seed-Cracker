//
// Created by imt96 on 28/12/2026.
//

#pragma once
#include "DebugCollapse.h"
#include "FinderCollapse.h"
#include "FoundBiomeCollapse.h"
#include "FoundStructureCollapse.h"
#include "ui/Component.h"

class Menu: public Component {
    friend ModUI;
    friend class UiEventHandler;
    FoundStructureCollapse foundStructures_;
    FinderCollapse configCollapse_;
    DebugCollapse debugCollapse_;
    FoundBiomeCollapse foundBiomes_;
public:
    void render(FinderEventQueue* queue) override;
};
