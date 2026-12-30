#include "ui/pages/page_parts.hpp"

namespace etu::ui::pages {

void PressKey(UiContext& context) {
    PressKeySettings& press = context.settings.pressKeys[static_cast<std::size_t>(context.InstanceOf(MacroId::PressKey))];
    const PressKeySettings defaults;
    KeyRow(context, "Key to press", "output", press.output, defaults.output);
    IntRow("Hold it for", press.holdMs, defaults.holdMs);
    IntRow("Wait before pressing", press.delayMs, defaults.delayMs);
    HowToUse({"Press your key and ETU taps the other key for you. This is good for very small steps, also in the air."});
}

}