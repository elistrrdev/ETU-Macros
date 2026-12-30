#include "macros/catalog.hpp"

#include "macros/loop_switch.hpp"
#include "macros/repeat_loop.hpp"

namespace etu {

namespace {

int HalfOf(double delayMs) {
    return std::max(static_cast<int>((delayMs + 0.5) / 2.0), 1);
}

class SpamInstance {
public:
    void Tick(MacroContext& context, const SpamKeySettings& settings) {
        if (!settings.trigger.enabled || !context.roblox.Allows(context.settings->global)) {
            Pause();
        } else if (switch_.Update(context.IsKeyPressed(settings.trigger.key), settings.hold)) {
            loop_.Run(context.workers, {settings.output, HalfOf(settings.delayMs)});
        } else {
            loop_.Stop();
        }
    }

    void Pause() {
        switch_.Reset();
        loop_.Stop();
    }

private:
    LoopSwitch switch_;
    RepeatLoop loop_{RepeatLoop::Ending::FullRound};
};

class SpamKey final : public Macro {
public:
    void Tick(MacroContext& context) override {
        const std::vector<SpamKeySettings>& settings = context.settings->spamKeys;
        instances_.resize(settings.size());
        for (std::size_t index = 0; index < settings.size(); ++index) {
            instances_[index].Tick(context, settings[index]);
        }
    }

    void Pause() override {
        for (SpamInstance& instance : instances_) {
            instance.Pause();
        }
    }

private:
    std::vector<SpamInstance> instances_;
};

}

MacroPtr MakeSpamKey() {
    return std::make_unique<SpamKey>();
}

}