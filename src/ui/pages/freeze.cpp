#include "ui/pages/page_parts.hpp"

namespace etu::ui::pages {

namespace {

constexpr float kLongestFreeze = 9.8f;

}

void Freeze(UiContext& context) {
    FreezeSettings& freeze = context.settings.freeze;
    const FreezeSettings defaults;
    Toggle("Press once to freeze, press again to unfreeze", freeze.toggle);
    SecondsRow("Unfreeze by itself after", freeze.maxSeconds, defaults.maxSeconds, kLongestFreeze);
    IntRow("Then stay unfrozen for", freeze.unfreezeMs, defaults.unfreezeMs);
    Toggle("Freeze every process with this name (only for games other than Roblox)", freeze.allProcesses);
    HowToUse({
        "Hold the key to freeze Roblox and let go to unfreeze it. Many timing tricks start with this, like high jumps with lag or long clips.",
        "Roblox disconnects you after about 10 frozen seconds. That is why the macro unfreezes for a short moment by itself.",
    });
}

}