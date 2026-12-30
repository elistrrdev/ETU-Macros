#include "ui/pages/page_parts.hpp"

#include "core/camera_math.hpp"

namespace etu::ui::pages {

namespace {

constexpr double kDegreeLimit = 1000000.0;

void DrawTurn(WallhopSettings& wallhop, const WallhopSettings& defaults, const GlobalSettings& global) {
    if (DecimalRow("Turn", wallhop.degrees, defaults.degrees, "degrees", -kDegreeLimit, kDegreeLimit)) {
        wallhop.pixels = camera::FlickPixels(wallhop.degrees, global.sensitivity, global.camFix);
    }
    const int defaultPixels = camera::FlickPixels(defaults.degrees, global.sensitivity, global.camFix);
    if (IntRow("Turn in pixels", wallhop.pixels, defaultPixels, "pixels", kPixelRange)) {
        wallhop.degrees = camera::FlickDegrees(wallhop.pixels, global.sensitivity, global.camFix);
    }
    IntRow("Move up or down", wallhop.vertical, defaults.vertical, "pixels", kPixelRange);
}

void DrawJump(UiContext& context, WallhopSettings& wallhop, const WallhopSettings& defaults) {
    Toggle("Jump", wallhop.jump);
    ImGui::BeginDisabled(!wallhop.jump);
    KeyRow(context, "Jump key", "jumpkey", wallhop.jumpKey, defaults.jumpKey);
    ImGui::EndDisabled();
}

}

void Wallhop(UiContext& context) {
    WallhopSettings& wallhop = context.settings.wallhops[static_cast<std::size_t>(context.InstanceOf(MacroId::Wallhop))];
    const WallhopSettings defaults;
    DrawTurn(wallhop, defaults, context.settings.global);
    IntRow("Length", wallhop.lengthMs, defaults.lengthMs);
    IntRow("Wait before jumping", wallhop.bonusDelayMs, defaults.bonusDelayMs);
    Toggle("Turn to the left", wallhop.left);
    Toggle("Turn back", wallhop.flickBack);
    DrawJump(context, wallhop, defaults);
    HowToUse({
        "The angle is only right when your sensitivity at the top is right.",
        "Stand where two wall parts meet on top of each other and press the key. The macro turns and jumps, so you can jump a second time off the wall.",
    });
}

}