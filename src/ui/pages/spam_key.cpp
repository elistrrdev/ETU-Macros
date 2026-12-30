#include "ui/pages/page_parts.hpp"

namespace etu::ui::pages {

namespace {

constexpr double kLongestDelay = 60000.0;

}

void SpamKey(UiContext& context) {
    SpamKeySettings& spam = context.settings.spamKeys[static_cast<std::size_t>(context.InstanceOf(MacroId::SpamKey))];
    const SpamKeySettings defaults;
    KeyRow(context, "Key to press", "output", spam.output, defaults.output);
    DecimalRow("Delay", spam.delayMs, defaults.delayMs, "ms", 0.0, kLongestDelay);
    Toggle(kHoldLabel, spam.hold);
    HowToUse({
        "ETU presses the key again and again very fast, for example to click or to use an item. A delay of 0 ms is at your own risk.",
        "To clip with an item, go near the wall, start the macro and hold W. Fewer FPS often help.",
    });
}

}