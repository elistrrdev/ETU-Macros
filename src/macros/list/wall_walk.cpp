#include "macros/catalog.hpp"

#include "macros/loop_switch.hpp"
#include "platform/input.hpp"
#include "platform/timing.hpp"

namespace etu {

namespace {

int TurnLength(int fps) {
    const float frame = 1000.0f / static_cast<float>(std::max(fps, 1));
    return std::max(static_cast<int>((frame + 0.5f) * 1.1f), 1);
}

class WallWalk final : public Macro {
public:
    void Tick(MacroContext& context) override {
        const WallWalkSettings& settings = context.settings->wallWalk;
        if (loop_.ShouldRun(context, settings.trigger, settings.hold)) {
            const int side = settings.left ? -settings.pixels : settings.pixels;
            input::MoveMouse(side, 0);
            Wait(TurnLength(context.settings->global.fps));
            input::MoveMouse(-side, 0);
            std::this_thread::sleep_for(std::chrono::microseconds(settings.delayUs));
        }
    }

private:
    LoopSwitch loop_;
};

}

MacroPtr MakeWallWalk() {
    return std::make_unique<WallWalk>();
}

}