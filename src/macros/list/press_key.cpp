#include "macros/catalog.hpp"

#include "platform/input.hpp"
#include "platform/timing.hpp"

namespace etu {

namespace {

void Perform(const PressKeySettings& settings) {
    if (settings.output == settings.trigger.key) {
        input::Release(settings.output);
    }
    Wait(settings.delayMs);
    input::Tap(settings.output, std::max(settings.holdMs, 1));
}

class PressKey final : public Macro {
public:
    void Tick(MacroContext& context) override {
        const std::vector<PressKeySettings>& instances = context.settings->pressKeys;
        edges_.resize(instances.size());
        for (std::size_t index = 0; index < instances.size(); ++index) {
            const PressKeySettings& settings = instances[index];
            if (edges_[index].Rising(context.IsPressed(settings.trigger))) {
                context.workers.Run([settings] { Perform(settings); });
            }
        }
    }

private:
    std::vector<Edge> edges_;
};

}

MacroPtr MakePressKey() {
    return std::make_unique<PressKey>();
}

}