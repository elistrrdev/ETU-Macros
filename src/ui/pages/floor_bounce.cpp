#include "ui/pages/page_parts.hpp"

namespace etu::ui::pages {

void FloorBounce(UiContext& context) {
    FloorBounceSettings& bounce = context.settings.floorBounce;
    const FloorBounceSettings defaults;
    Toggle("Add a Helicopter High Jump for a little more height (experimental, not recommended)", bounce.highJump);
    if (ImGui::CollapsingHeader("High jump timing")) {
        IntRow("Unfreeze to shiftlock", bounce.shiftDelayMs, defaults.shiftDelayMs);
        IntRow("Shiftlock to spinning", bounce.spinDelayMs, defaults.spinDelayMs);
        IntRow("Time spent spinning", bounce.spinMs, defaults.spinMs);
    }
    HowToUse({
        "Stand on flat ground and press the key to jump much higher than normal. The height is not the same every time.",
        "You need an R6 character, normal gravity and at least 160 FPS.",
    });
}

}