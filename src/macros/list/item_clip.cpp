#include "macros/catalog.hpp"

#include "macros/actions.hpp"
#include "macros/loop_switch.hpp"
#include "macros/repeat_loop.hpp"

namespace etu {

namespace {

class ItemClip final : public Macro {
public:
    void Tick(MacroContext& context) override {
        const ItemClipSettings& settings = context.settings->itemClip;
        if (switch_.ShouldRun(context, settings.trigger, settings.hold)) {
            loop_.Run(context.workers, {actions::SlotKey(settings.slot), std::max(settings.delayMs / 2, 1)});
        } else {
            loop_.Stop();
        }
    }

    void Pause() override { loop_.Stop(); }

private:
    LoopSwitch switch_;
    RepeatLoop loop_{RepeatLoop::Ending::FullRound};
};

}

MacroPtr MakeItemClip() {
    return std::make_unique<ItemClip>();
}

}