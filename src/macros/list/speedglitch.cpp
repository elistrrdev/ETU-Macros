#include "macros/catalog.hpp"

#include "macros/loop_switch.hpp"
#include "macros/spin_loop.hpp"

namespace etu {

namespace {

class Speedglitch final : public Macro {
public:
    void Tick(MacroContext& context) override {
        const SpeedglitchSettings& settings = context.settings->speedglitch;
        spin_.Update(context.workers, switch_.ShouldRun(context, settings.trigger, settings.hold), *context.settings);
    }

    void Pause() override { spin_.Stop(); }

private:
    LoopSwitch switch_;
    SpinLoop spin_;
};

}

MacroPtr MakeSpeedglitch() {
    return std::make_unique<Speedglitch>();
}

}