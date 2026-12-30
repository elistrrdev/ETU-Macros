#include "ui/pages/page_parts.hpp"

namespace etu::ui::pages {

void LedgeBounce(UiContext& context) {
    LedgeBounceSettings& bounce = context.settings.ledgeBounce;
    Toggle("Bounce to the left side", bounce.left);
    Toggle("Stay sideways after the bounce", bounce.stayHorizontal);
    Toggle("Hold the movement keys for me", bounce.autoHold);
    HowToUse({
        "You fall off an edge and bounce back up. Set your sensitivity and Cam-Fix at the top first. It works best from 120 FPS on.",
        "Stand at the edge with the camera sideways and half of your left foot over the edge, then press the key.",
    });
}

}