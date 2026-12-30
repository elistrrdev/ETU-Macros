#include "macros/catalog.hpp"

#include "macros/loop_switch.hpp"
#include "macros/round_loop.hpp"
#include "platform/input.hpp"
#include "platform/timing.hpp"

namespace etu {

namespace {

struct Flick {
    int pixels = 0;
    int turnMs = 1;
    int delayUs = 0;
};

int TurnLength(int fps) {
    const float frame = 1000.0f / static_cast<float>(std::max(fps, 1));
    return std::max(static_cast<int>((frame + 0.5f) * 1.1f), 1);
}

void Perform(const Flick& flick) {
    input::MoveMouse(flick.pixels, 0);
    Wait(flick.turnMs);
    input::MoveMouse(-flick.pixels, 0);
    std::this_thread::sleep_for(std::chrono::microseconds(flick.delayUs));
}

class WallWalk final : public Macro {
public:
    void Tick(MacroContext& context) override {
        const WallWalkSettings& settings = context.settings->wallWalk;
        if (!switch_.ShouldRun(context, settings.trigger, settings.hold)) {
            loop_.Stop();
            return;
        }
        const Flick flick{settings.left ? -settings.pixels : settings.pixels, TurnLength(context.settings->global.fps),
            settings.delayUs};
        loop_.Run(context.workers, flick, [](const Flick& current, const auto&) { Perform(current); });
    }

    void Pause() override { loop_.Stop(); }

private:
    LoopSwitch switch_;
    RoundLoop<Flick> loop_;
};

}

MacroPtr MakeWallWalk() {
    return std::make_unique<WallWalk>();
}

}