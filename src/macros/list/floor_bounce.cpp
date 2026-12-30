#include "macros/catalog.hpp"

#include "platform/input.hpp"
#include "platform/timing.hpp"

namespace etu {

namespace {

constexpr Hotkey kJumpKey = VK_SPACE;
constexpr int kJumpMs = 521;
constexpr int kFreezeMs = 72;
constexpr int kBetweenFreezesMs = 72;
constexpr int kShiftLockEndMs = 100;

void FreezeOnce(const Roblox::Processes& targets) {
    const FrozenScope frozen(targets);
    Wait(kFreezeMs);
}

void AddHighJump(const FloorBounceSettings& bounce, Hotkey shiftLockKey, std::atomic<bool>& spinning) {
    Wait(bounce.shiftDelayMs);
    input::Hold(shiftLockKey);
    Wait(bounce.spinDelayMs);
    spinning.store(true, std::memory_order_release);
    Wait(bounce.spinMs);
    spinning.store(false, std::memory_order_release);
    Wait(kShiftLockEndMs);
    input::Release(shiftLockKey);
}

void Perform(const Settings& settings, const Roblox::Processes& targets, std::atomic<bool>& spinning) {
    input::Hold(kJumpKey);
    Wait(kJumpMs);
    FreezeOnce(targets);
    Wait(kBetweenFreezesMs);
    FreezeOnce(targets);
    input::Release(kJumpKey);
    if (settings.floorBounce.highJump) {
        AddHighJump(settings.floorBounce, settings.global.shiftLockKey, spinning);
    }
}

class FloorBounce final : public Macro {
public:
    void Tick(MacroContext& context) override {
        const SettingsPtr settings = context.settings;
        if (edge_.Rising(context.IsPressed(settings->floorBounce.trigger))) {
            context.workers.Run([settings, targets = context.roblox.CurrentTargets(*settings), &spinning = context.spinning] {
                Perform(*settings, targets, spinning);
            });
        }
    }

private:
    Edge edge_;
};

}

MacroPtr MakeFloorBounce() {
    return std::make_unique<FloorBounce>();
}

}