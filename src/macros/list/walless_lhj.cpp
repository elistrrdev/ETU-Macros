#include "macros/catalog.hpp"

#include "macros/actions.hpp"
#include "platform/input.hpp"
#include "platform/timing.hpp"

namespace etu {

namespace {

constexpr Hotkey kJumpKey = VK_SPACE;
constexpr int kSideToJumpMs = 15;
constexpr int kJumpToFreezeMs = 30;
constexpr int kFreezeToReleaseMs = 50;
constexpr int kFrozenMs = 500;
constexpr int kShiftLockMs = 50;

void Perform(const Settings& settings, const Roblox::Processes& targets) {
    const Hotkey side = settings.wallessLhj.left ? 'A' : 'D';
    input::Hold(side);
    Wait(kSideToJumpMs);
    input::Hold(kJumpKey);
    Wait(kJumpToFreezeMs);
    {
        const FrozenScope frozen(targets);
        Wait(kFreezeToReleaseMs);
        input::Release(side);
        Wait(kFrozenMs);
        actions::HoldShiftLock(settings.global);
    }
    Wait(kShiftLockMs);
    actions::ReleaseShiftLock(settings.global);
    input::Release(kJumpKey);
}

class WallessLhj final : public Macro {
public:
    void Tick(MacroContext& context) override {
        const SettingsPtr settings = context.settings;
        if (edge_.Rising(context.IsPressed(settings->wallessLhj.trigger))) {
            context.workers.Run([settings, targets = context.roblox.CurrentTargets(*settings)] { Perform(*settings, targets); });
        }
    }

private:
    Edge edge_;
};

}

MacroPtr MakeWallessLhj() {
    return std::make_unique<WallessLhj>();
}

}