#include "ui/pages/page_parts.hpp"

namespace etu::ui::pages {

void ItemClip(UiContext& context) {
    ItemClipSettings& clip = context.settings.itemClip;
    const ItemClipSettings defaults;
    IntRow("Item slot", clip.slot, defaults.slot, "", kSlotRange);
    IntRow("Delay", clip.delayMs, defaults.delayMs);
    Toggle(kHoldLabel, clip.hold);
    HowToUse({
        "Equipping and unequipping an item quickly can push you through thin walls. Use shiftlock at the wall, press the key, jump and hold W.",
        "You need some luck for this. Fewer FPS can help.",
    });
}

}