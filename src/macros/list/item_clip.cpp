#include "macros/catalog.hpp"

#include "macros/actions.hpp"
#include "macros/loop_switch.hpp"
#include "platform/input.hpp"
#include "platform/timing.hpp"

namespace etu {

namespace {

class ItemClip final : public Macro {
public:
    void Tick(MacroContext& context) override {
        const ItemClipSettings& settings = context.settings->itemClip;
        if (loop_.ShouldRun(context, settings.trigger, settings.hold)) {
            const int half = std::max(settings.delayMs / 2, 1);
            input::Tap(actions::SlotKey(settings.slot), half);
            Wait(half);
        }
    }

private:
    LoopSwitch loop_;
};

}

MacroPtr MakeItemClip() {
    return std::make_unique<ItemClip>();
}

}