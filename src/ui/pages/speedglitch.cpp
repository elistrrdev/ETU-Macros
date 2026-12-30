#include "ui/pages/page_parts.hpp"

#include "core/camera_math.hpp"

namespace etu::ui::pages {

void Speedglitch(UiContext& context) {
    const GlobalSettings& global = context.settings.global;
    SpeedglitchSettings& glitch = context.settings.speedglitch;
    IntRow("180 degree turn", glitch.pixels, camera::SpeedglitchPixels(global.sensitivity, global.camFix), "pixels", kPixelRange);
    MutedParagraph("ETU calculates this from your sensitivity and Cam-Fix.");
    Toggle(kHoldLabel, glitch.hold);
    HowToUse({
        "Turn shiftlock on and press the key once. Then jump and hold W, and you fly forward very fast. You need a COM offset for this.",
        "The camera has to turn exactly 180 degrees. If it does not, the sensitivity or Cam-Fix at the top is wrong.",
    });
}

}