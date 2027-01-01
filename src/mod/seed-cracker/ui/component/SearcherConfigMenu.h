//
// Created by imt96 on 01/01/2027.
//

#pragma once
#include "SearchTypes.h"
#include "ui/Component.h"

#include <vector>

class SearcherConfigMenu : public Component {
    friend ModUI;
    friend class UiEventHandler;
    std::vector<AvailableDevice> available_devices_;
    SearchOpts defaultOpts;
    SearchOpts currentOpts;
public:
    void render(CrackerEventQueue* queue) override;
};
