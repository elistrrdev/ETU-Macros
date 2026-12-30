#include "macros/catalog.hpp"

#include "core/macro_info.hpp"
#include "macros/actions.hpp"
#include "macros/busy_flag.hpp"
#include "platform/input.hpp"
#include "platform/timing.hpp"

namespace etu {

namespace {

constexpr std::array<int, kEmotes.size()> kEmoteDelaysMs{880, 240, 16};
constexpr int kEquipMs = 4;
constexpr int kEquippedMs = 4;

void UnequipDuringEmote(const ItemUnequipSettings& settings, std::size_t emote) {
    const Hotkey slot = actions::SlotKey(settings.slot);
    Wait(kEmoteDelaysMs[emote]);
    input::Tap(slot, kEquipMs);
    Wait(kEquippedMs);
    if (!settings.keepEquipped) {
        input::Hold(slot);
    }
    input::Release(slot);
}

void Perform(const Settings& settings) {
    const ItemUnequipSettings& unequip = settings.itemUnequip;
    if (!unequip.message.empty()) {
        actions::SendChat(settings.global, unequip.message, unequip.sendKey);
        return;
    }
    const std::size_t emote = std::min(static_cast<std::size_t>(std::max(unequip.emote, 0)), kEmotes.size() - 1);
    actions::SendChat(settings.global, kEmotes[emote], unequip.sendKey);
    UnequipDuringEmote(unequip, emote);
}

class ItemUnequip final : public Macro {
public:
    void Tick(MacroContext& context) override {
        const SettingsPtr settings = context.settings;
        if (edge_.Rising(context.IsPressed(settings->itemUnequip.trigger)) && busy_.TryAcquire()) {
            context.workers.Run(busy_.Guard([settings] { Perform(*settings); }));
        }
    }

private:
    Edge edge_;
    BusyFlag busy_;
};

}

MacroPtr MakeItemUnequip() {
    return std::make_unique<ItemUnequip>();
}

}