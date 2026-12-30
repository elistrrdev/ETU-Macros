#include "macros/catalog.hpp"

#include "macros/actions.hpp"
#include "platform/input.hpp"

namespace etu {

namespace {

class ItemDesync final : public Macro {
public:
    void Tick(MacroContext& context) override {
        const ItemDesyncSettings& settings = context.settings->itemDesync;
        if (context.IsPressed(settings.trigger)) {
            const Hotkey slot = actions::SlotKey(settings.slot);
            input::Tap(slot, 0);
            input::Tap(slot, 0);
        }
    }
};

}

MacroPtr MakeItemDesync() {
    return std::make_unique<ItemDesync>();
}

}