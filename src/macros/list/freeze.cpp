#include "macros/catalog.hpp"

#include "platform/timing.hpp"

namespace etu {

namespace {

using Clock = std::chrono::steady_clock;
using Seconds = std::chrono::duration<float>;

class Freeze final : public Macro {
public:
    ~Freeze() override { Unfreeze(); }

    void Tick(MacroContext& context) override {
        const FreezeSettings& settings = context.settings->freeze;
        if (!settings.trigger.enabled) {
            Pause();
            return;
        }
        const bool toggle = settings.toggle || IsWheel(settings.trigger.key);
        const bool pressed = ReadKey(context, settings.trigger.key);
        const bool allowed = context.roblox.Allows(context.settings->global);
        const bool newPress = edge_.Rising(pressed);

        const bool wanted = toggle ? IsFrozen() != newPress : pressed;
        if (IsFrozen() && !(wanted && (toggle || allowed))) {
            Unfreeze();
        } else if (!IsFrozen() && wanted && allowed) {
            FreezeTargets(context);
        }
        if (IsFrozen() && Seconds(Clock::now() - frozenAt_).count() >= settings.maxSeconds) {
            Breathe(context, settings, toggle);
        }
    }

    void Pause() override {
        Unfreeze();
        edge_.Reset();
    }

private:
    bool IsFrozen() const { return !frozen_.empty(); }

    bool ReadKey(MacroContext& context, Hotkey key) const {
        return IsFrozen() ? context.hotkeys.IsPressed(key) : context.IsKeyPressed(key);
    }

    void FreezeTargets(MacroContext& context) {
        if (!TryFreeze(context.roblox.CurrentTargets(*context.settings))) {
            context.roblox.Refresh(*context.settings, true);
            TryFreeze(context.roblox.Targets());
        }
    }

    bool TryFreeze(const Roblox::Processes& targets) {
        if (!Roblox::SetFrozen(targets, true)) {
            return false;
        }
        frozen_ = targets;
        frozenAt_ = Clock::now();
        return true;
    }

    void Unfreeze() {
        Roblox::SetFrozen(frozen_, false);
        frozen_.clear();
    }

    void Breathe(MacroContext& context, const FreezeSettings& settings, bool toggle) {
        Unfreeze();
        Wait(settings.unfreezeMs);
        context.hotkeys.BeginTick(std::nullopt);
        if (toggle || context.hotkeys.IsPressed(settings.trigger.key)) {
            FreezeTargets(context);
        }
    }

    Edge edge_;
    Roblox::Processes frozen_;
    Clock::time_point frozenAt_{};
};

}

MacroPtr MakeFreeze() {
    return std::make_unique<Freeze>();
}

}