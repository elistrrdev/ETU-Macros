#include "ui/pages/page_parts.hpp"

#include "core/camera_math.hpp"

namespace etu::ui::pages {

namespace {

constexpr Range kMicrosecondRange{0, 10000000};

}

void WallWalk(UiContext& context) {
    const GlobalSettings& global = context.settings.global;
    WallWalkSettings& walk = context.settings.wallWalk;
    IntRow("Turn", walk.pixels, camera::WallWalkPixels(global.sensitivity, global.camFix), "pixels", kPixelRange);
    MutedParagraph("ETU calculates this from your sensitivity and Cam-Fix. It should stay small.");
    IntRow("Delay between turns", walk.delayUs, WallWalkSettings{}.delayUs, "microseconds", kMicrosecondRange);
    Toggle("Turn to the left", walk.left);
    Toggle(kHoldLabel, walk.hold);
    HowToUse({
        "Walk along the gap between two wall parts that are on top of each other. Go to the gap at a small angle, press the key and hold W and D, or W and A when it turns to the left.",
        "It already works with 60 FPS and gets steadier with more.",
    });
}

}