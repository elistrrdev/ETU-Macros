#include "ui/pages/page_parts.hpp"

namespace etu::ui::pages {

namespace {

void DrawTiming(HighJumpSettings& jump, const HighJumpSettings& defaults) {
    if (!ImGui::CollapsingHeader("Timing")) {
        return;
    }
    Toggle("Use my own freeze length", jump.customFreeze);
    ImGui::BeginDisabled(!jump.customFreeze);
    IntRow("Freeze length", jump.freezeMs, defaults.freezeMs);
    ImGui::EndDisabled();
    IntRow("Unfreeze to shiftlock", jump.shiftDelayMs, defaults.shiftDelayMs);
    IntRow("Shiftlock to spinning", jump.spinDelayMs, defaults.spinDelayMs);
    IntRow("Shiftlock held after that", jump.shiftHoldMs, defaults.shiftHoldMs);
}

void DrawAutomaticKeys(UiContext& context, HighJumpSettings& jump, const HighJumpSettings& defaults) {
    if (!ImGui::CollapsingHeader("Automatic keys")) {
        return;
    }
    KeyRow(context, "First key", "first", jump.firstKey, defaults.firstKey);
    IntRow("Wait after the first key", jump.firstKeyMs, defaults.firstKeyMs);
    KeyRow(context, "Second key", "second", jump.secondKey, defaults.secondKey);
    IntRow("Wait after the second key", jump.secondKeyMs, defaults.secondKeyMs);
}

}

void HighJump(UiContext& context) {
    HighJumpSettings& jump = context.settings.highJump;
    const HighJumpSettings defaults;
    IntRow("Length of the spin", jump.flickMs, defaults.flickMs);
    Toggle("Shorter freeze (speedrunner mode)", jump.fast);
    Toggle("Press the jump keys for me (very experimental, better with high FPS and a flat angle to the wall)", jump.autoInputs);
    DrawTiming(jump, defaults);
    DrawAutomaticKeys(context, jump, defaults);
    HowToUse({
        "Set your sensitivity and Cam-Fix at the top first. You also need a COM offset, the macro Item Unequip COM Offset can make one.",
        "Stand with your back close to the wall, turn your body a bit to the left and let the camera look at the wall. Hold W, then press the key.",
    });
}

}