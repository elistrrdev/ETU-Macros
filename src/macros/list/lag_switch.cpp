#include "macros/catalog.hpp"

namespace etu {

namespace {

using Clock = std::chrono::steady_clock;
using Seconds = std::chrono::duration<float>;

class LagSwitchMacro final : public Macro {
public:
    LagSwitchMacro(LagSwitch& lagSwitch, std::atomic<bool>& adminNeeded) : lagSwitch_(lagSwitch), adminNeeded_(adminNeeded) {}

    void Tick(MacroContext& context) override {
        const LagSwitchSettings& settings = context.settings->lagSwitch;
        lagSwitch_.Configure(settings);
        lagSwitch_.SetTargets(context.roblox.Targets());
        if (!settings.trigger.enabled || !context.roblox.Allows(context.settings->global)) {
            Pause();
            return;
        }
        const bool pressed = context.IsKeyPressed(settings.trigger.key);
        const bool newPress = edge_.Rising(pressed);
        if (newPress && !lagSwitch_.IsRunning() && !Start()) {
            return;
        }
        UpdateWanted(settings, pressed, newPress);
        const bool pausing = wanted_ && settings.autoUnlag && TakesBreak(settings);
        lagSwitch_.SetBlocking(wanted_ && !pausing);
    }

    void Pause() override {
        wanted_ = false;
        edge_.Reset();
        lagSwitch_.SetBlocking(false);
    }

private:
    bool Start() {
        const LagSwitch::StartResult result = lagSwitch_.Start();
        if (result == LagSwitch::StartResult::NeedsAdmin) {
            adminNeeded_.store(true, std::memory_order_release);
        }
        return result == LagSwitch::StartResult::Started;
    }

    void UpdateWanted(const LagSwitchSettings& settings, bool pressed, bool newPress) {
        const bool chosen = settings.toggle ? wanted_ != newPress : pressed;
        const bool wanted = chosen && lagSwitch_.IsRunning();
        if (wanted && !wanted_) {
            startedAt_ = Clock::now();
        }
        wanted_ = wanted;
    }

    bool TakesBreak(const LagSwitchSettings& settings) {
        const auto now = Clock::now();
        const float elapsed = Seconds(now - startedAt_).count();
        if (elapsed < settings.maxSeconds) {
            return false;
        }
        if (settings.toggle) {
            wanted_ = false;
        } else if (elapsed >= settings.maxSeconds + static_cast<float>(settings.unlagMs) / 1000.0f) {
            startedAt_ = now;
        }
        return true;
    }

    LagSwitch& lagSwitch_;
    std::atomic<bool>& adminNeeded_;
    Edge edge_;
    bool wanted_ = false;
    Clock::time_point startedAt_{};
};

}

MacroPtr MakeLagSwitch(LagSwitch& lagSwitch, std::atomic<bool>& adminNeeded) {
    return std::make_unique<LagSwitchMacro>(lagSwitch, adminNeeded);
}

}