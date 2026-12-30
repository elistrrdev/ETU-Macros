#include "ui/pages/page_parts.hpp"

namespace etu::ui::pages {

void ItemDesync(UiContext& context) {
    ItemDesyncSettings& desync = context.settings.itemDesync;
    IntRow("Item slot", desync.slot, ItemDesyncSettings{}.slot, "", kSlotRange);
    HowToUse({
        "Equip the item of this slot and keep the key held for 4 to 7 seconds. After that the server and other players see the item differently than you.",
        "Items that play sounds through the server do not work well with this.",
    });
}

}