#include "ui/pages/pages.hpp"

namespace etu::ui::pages {

namespace {

void DrawLaunch(PrisonLaunchSettings& launch, const char* turn) {
    const PrisonLaunchSettings defaults;
    Section("Timing");
    IntRow("C to freeze", launch.freezeDelayMs, defaults.freezeDelayMs, "ms", {0, 1000});
    IntRow("Freeze length", launch.freezeMs, defaults.freezeMs, "ms", {0, 9000});
    IntRow("Speedglitch after unfreezing", launch.glitchMs, defaults.glitchMs, "ms", {0, 5000});
    Section("How to use");
    Paragraph("Set your sensitivity, FPS and Cam-Fix at the top first. Crouch, stand in the right position and press the key once.");
    Paragraph("The macro does the rest: hold jump, uncrouch with C, freeze Roblox, hold Speedglitch, unfreeze, stop Speedglitch in the air and turn around.");
    MutedParagraph(turn);
}

}

void PrisonWindow(UiContext& context) {
    RowLabel("Jump key");
    context.keyBinder.Draw("jumpkey", context.settings.prisonWindow.jumpKey, PrisonWindowSettings{}.jumpKey);
    Section("How to use");
    Paragraph("Set your sensitivity and Cam-Fix at the top first. Stand at the window of the cell and press the key.");
}

void PrisonTable(UiContext& context) {
    DrawLaunch(context.settings.prisonTable, "Turn at the end: 180 degrees.");
}

void PrisonBleachers(UiContext& context) {
    DrawLaunch(context.settings.prisonBleachers, "Turn at the end: 90 degrees to the right.");
}

void PrisonBenchPress(UiContext& context) {
    DrawLaunch(context.settings.prisonBenchPress, "Turn at the end: 180 degrees.");
}

}