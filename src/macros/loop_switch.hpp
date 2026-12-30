#pragma once

#include "macros/macro.hpp"

namespace etu {

class LoopSwitch {
public:
    bool Update(bool pressed, bool hold) {
        if (edge_.Rising(pressed)) {
            on_ = !on_;
        }
        if (hold && !pressed) {
            on_ = false;
        }
        return on_;
    }

    bool ShouldRun(MacroContext& context, const Trigger& trigger, bool hold) {
        return Update(context.IsPressed(trigger), hold) && trigger.enabled && context.roblox.Allows(context.settings->global);
    }

    void Reset() {
        on_ = false;
        edge_.Reset();
    }

private:
    Edge edge_;
    bool on_ = false;
};

}