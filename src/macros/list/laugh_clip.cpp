#include "macros/catalog.hpp"

#include "macros/actions.hpp"
#include "macros/busy_flag.hpp"
#include "platform/input.hpp"
#include "platform/timing.hpp"

namespace etu {

namespace {

constexpr const char* kLaugh = "/e laugh";
constexpr Hotkey kJumpKey = VK_SPACE;
constexpr Hotkey kBackKey = 'S';
constexpr int kLaughStartMs = 248;
constexpr int kStepMs = 25;

void Perform(const Settings& settings) {
    const bool walkBack = !settings.laughClip.skipBackKey;
    actions::SendChat(settings.global, kLaugh, settings.itemUnequip.sendKey);
    Wait(kLaughStartMs);
    input::Hold(kJumpKey);
    actions::HoldShiftLock(settings.global);
    if (walkBack) {
        input::Hold(kBackKey);
    }
    Wait(kStepMs);
    input::Release(kJumpKey);
    actions::ReleaseShiftLock(settings.global);
    Wait(kStepMs);
    if (walkBack) {
        input::Release(kBackKey);
    }
}

class LaughClip final : public Macro {
public:
    void Tick(MacroContext& context) override {
        const SettingsPtr settings = context.settings;
        if (edge_.Rising(context.IsPressed(settings->laughClip.trigger)) && busy_.TryAcquire()) {
            context.workers.Run(busy_.Guard([settings] { Perform(*settings); }));
        }
    }

private:
    Edge edge_;
    BusyFlag busy_;
};

}

MacroPtr MakeLaughClip() {
    return std::make_unique<LaughClip>();
}

}