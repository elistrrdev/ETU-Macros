#include "macros/catalog.hpp"

#include "core/camera_math.hpp"
#include "platform/input.hpp"
#include "platform/timing.hpp"

namespace etu {

namespace {

constexpr Hotkey kForwardKey = 'W';
constexpr Hotkey kBackKey = 'S';
constexpr int kFallMs = 90;
constexpr int kBackMs = 40;
constexpr int kSideMs = 16;
constexpr int kForwardMs = 70;

struct Bounce {
    int turn;
    Hotkey side;
    bool stayHorizontal;
    bool autoHold;
};

void TurnMouse(int pixels) {
    input::MoveMouse(pixels, 0);
}

void EndSideways(const Bounce& bounce) {
    input::Hold(kForwardKey);
    TurnMouse(bounce.turn);
    Wait(kForwardMs);
    input::Release(kForwardKey);
    TurnMouse(-bounce.turn);
    if (bounce.autoHold) {
        input::Hold(bounce.side);
    }
}

void EndForward(const Bounce& bounce) {
    if (bounce.autoHold) {
        input::Hold(kForwardKey);
    }
    TurnMouse(bounce.turn);
}

void Perform(const Bounce& bounce) {
    TurnMouse(-bounce.turn);
    Wait(kFallMs);
    input::Tap(kBackKey, kBackMs);
    TurnMouse(bounce.turn);
    input::Tap(bounce.side, kSideMs);
    if (bounce.stayHorizontal) {
        EndSideways(bounce);
    } else {
        EndForward(bounce);
    }
}

class LedgeBounce final : public Macro {
public:
    void Tick(MacroContext& context) override {
        const LedgeBounceSettings& settings = context.settings->ledgeBounce;
        if (!edge_.Rising(context.IsPressed(settings.trigger))) {
            return;
        }
        const GlobalSettings& global = context.settings->global;
        const int quarter = camera::QuarterTurnPixels(global.sensitivity, global.camFix);
        const Bounce bounce{settings.left ? -quarter : quarter, static_cast<Hotkey>(settings.left ? 'A' : 'D'),
            settings.stayHorizontal, settings.autoHold};
        context.workers.Run([bounce] { Perform(bounce); });
    }

private:
    Edge edge_;
};

}

MacroPtr MakeLedgeBounce() {
    return std::make_unique<LedgeBounce>();
}

}