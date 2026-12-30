#include "ui/pages/page_parts.hpp"

namespace etu::ui::pages {

namespace {

constexpr float kMessageWidth = 560.0f;

void DrawMessage(std::string& message) {
    Section("Own chat message");
    MutedParagraph("ETU types this message instead and does not use an item. Leave it empty for the normal macro.");
    TextField("##message", message, std::min(ImGui::GetContentRegionAvail().x, Px(kMessageWidth)));
}

}

void ItemUnequip(UiContext& context) {
    ItemUnequipSettings& unequip = context.settings.itemUnequip;
    const ItemUnequipSettings defaults;
    IntRow("Item slot", unequip.slot, defaults.slot, "", kSlotRange);
    ChoiceRow("Emote", unequip.emote, defaults.emote, {kEmotes[0], kEmotes[1], kEmotes[2]});
    KeyRow(context, "Key after the message", "send", unequip.sendKey, defaults.sendKey);
    Toggle("Keep the item equipped", unequip.keepEquipped);
    DrawMessage(unequip.message);
    HowToUse({
        "An emote and unequipping the item at the right time move your center of mass. This is called a COM offset, and Wall Helicopter High Jump, Speedglitch and Walless LHJ need it.",
        "Roblox has fixed this in many games. Equipping an item without an animation can still give you a small offset.",
    });
}

}