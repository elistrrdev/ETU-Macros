#include "macros/catalog.hpp"

#include "macros/actions.hpp"
#include "macros/loop_switch.hpp"

namespace etu {

namespace {

class Speedglitch final : public Macro {
public:
    void Tick(MacroContext& context) override {
        const SpeedglitchSettings& settings = context.settings->speedglitch;
        if (loop_.ShouldRun(context, settings.trigger, settings.hold)) {
            actions::Spin(settings.pixels, context.settings->global.fps);
        }
    }

private:
    LoopSwitch loop_;
};

}

MacroPtr MakeSpeedglitch() {
    return std::make_unique<Speedglitch>();
}

}