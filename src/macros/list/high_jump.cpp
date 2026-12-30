#include "macros/catalog.hpp"

#include "macros/actions.hpp"
#include "macros/spin_loop.hpp"
#include "platform/input.hpp"
#include "platform/timing.hpp"

namespace etu {

namespace {

constexpr int kFreezeMs = 500;
constexpr int kFastFreezeMs = 200;

int FreezeLength(const HighJumpSettings& settings) {
    if (settings.customFreeze) {
        return settings.freezeMs;
    }
    return settings.fast ? kFastFreezeMs : kFreezeMs;
}

void PressJumpKeys(const HighJumpSettings& jump) {
    input::Hold(jump.firstKey);
    Wait(jump.firstKeyMs);
    input::Hold(jump.secondKey);
    Wait(jump.secondKeyMs);
}

void SpinWithShiftLock(const HighJumpSettings& jump, const GlobalSettings& global, std::atomic<bool>& spinning) {
    Wait(jump.shiftDelayMs);
    actions::HoldShiftLock(global);
    Wait(jump.spinDelayMs);
    spinning.store(jump.flickMs > 0, std::memory_order_release);
    Wait(jump.shiftHoldMs);
    actions::ReleaseShiftLock(global);
    Wait(jump.flickMs);
    spinning.store(false, std::memory_order_release);
}

void Perform(const Settings& settings, const Roblox::Processes& targets, std::atomic<bool>& spinning) {
    const HighJumpSettings& jump = settings.highJump;
    if (jump.autoInputs) {
        PressJumpKeys(jump);
    }
    {
        const FrozenScope frozen(targets);
        Wait(FreezeLength(jump));
        if (jump.autoInputs) {
            input::Release(jump.firstKey);
            input::Release(jump.secondKey);
        }
    }
    SpinWithShiftLock(jump, settings.global, spinning);
}

class HighJump final : public Macro {
public:
    void Tick(MacroContext& context) override {
        const SettingsPtr settings = context.settings;
        if (edge_.Rising(context.IsPressed(settings->highJump.trigger))) {
            context.workers.Run([settings, targets = context.roblox.CurrentTargets(*settings), &spinning = context.spinning] {
                Perform(*settings, targets, spinning);
            });
        }
        spin_.Update(context.workers, context.spinning.load(std::memory_order_acquire), *settings);
    }

    void Pause() override { spin_.Stop(); }

private:
    Edge edge_;
    SpinLoop spin_;
};

}

MacroPtr MakeHighJump() {
    return std::make_unique<HighJump>();
}

}