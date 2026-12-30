#include "ui/pages/page_parts.hpp"

#include "platform/screen.hpp"

namespace etu::ui::pages {

namespace {

constexpr float kLongestLag = 15.0f;
constexpr Range kTextSizeRange{10, 100};

Range ScreenRange(int startMetric, int lengthMetric) {
    const int start = GetSystemMetrics(startMetric);
    return {start, start + GetSystemMetrics(lengthMetric)};
}

void DrawState(UiContext& context) {
    const Palette& colors = context.Colors();
    const bool running = context.lagSwitch.IsRunning();
    const bool lagging = running && context.lagSwitch.IsBlocking();
    const Color& color = lagging ? colors.warning : running ? colors.success : colors.textMuted;
    ImGui::PushStyleColor(ImGuiCol_Text, ToVec(color));
    Label(lagging ? "Lagging" : running ? "Running" : "Not running");
    ImGui::PopStyleColor();
}

void TurnOn(UiContext& context) {
    context.lagSwitch.Configure(context.settings.lagSwitch);
    if (context.lagSwitch.Start() == etu::LagSwitch::StartResult::NeedsAdmin) {
        context.shared.adminNeeded.store(true, std::memory_order_release);
    }
}

void DrawDriver(UiContext& context) {
    RowLabel("WinDivert driver");
    const bool running = context.lagSwitch.IsRunning();
    if (ImGui::Button(running ? "Turn off###driver" : "Turn on###driver")) {
        if (running) {
            context.lagSwitch.Stop();
        } else {
            TurnOn(context);
        }
    }
    ImGui::SameLine();
    DrawState(context);
    if (const std::string error = context.lagSwitch.Error(); !error.empty()) {
        ColoredParagraph(context.Colors().error, error.c_str());
    }
}

void DrawOwnDriver(LagSwitchSettings& lag, const Palette& colors) {
    Section("Advanced");
    Toggle("Use my own WinDivert files", lag.ownDriver);
    MutedParagraph("Loads the WinDivert.dll and WinDivert64.sys that are already beside ETU, from the next start of the driver on.");
    if (lag.ownDriver) {
        ColoredParagraph(colors.warning, "They run with admin rights. Only turn this on when you put them there yourself.");
    }
}

void DrawBlock(LagSwitchSettings& lag, const Palette& colors) {
    Section("Block");
    Toggle("What you send (others do not see you move)", lag.blockOutbound);
    Toggle("What you receive (you do not see others move)", lag.blockInbound);
    Toggle("Only Roblox", lag.robloxTraffic);
    Toggle("Also block TCP (websites and more)", lag.blockTcp);
    Toggle("Do not disconnect after 10 seconds (experimental)", lag.preventDisconnect);
    if (!lag.blockOutbound && !lag.blockInbound) {
        ColoredParagraph(colors.warning, "Both directions are off, so nothing is blocked.");
    }
}

void DrawFakeLagWarnings(const LagSwitchSettings& lag, const Palette& colors) {
    if (!lag.fakeLag) {
        return;
    }
    if (!lag.lagOutbound && !lag.lagInbound) {
        ColoredParagraph(colors.warning, "Fake lag has no direction, so nothing is delayed.");
    }
    if ((lag.blockOutbound && lag.lagOutbound) || (lag.blockInbound && lag.lagInbound)) {
        ColoredParagraph(colors.warning, "Blocking and fake lag are on for the same direction. Blocking wins there.");
    }
}

void DrawFakeLag(LagSwitchSettings& lag, const LagSwitchSettings& defaults, const Palette& colors) {
    Section("Fake lag");
    Toggle("Delay the traffic instead of blocking it, like a high ping", lag.fakeLag);
    ImGui::BeginDisabled(!lag.fakeLag);
    IntRow("Delay", lag.fakeLagMs, defaults.fakeLagMs);
    Toggle("Delay what you send", lag.lagOutbound);
    Toggle("Delay what you receive", lag.lagInbound);
    ImGui::EndDisabled();
    DrawFakeLagWarnings(lag, colors);
}

void DrawAutoStop(LagSwitchSettings& lag, const LagSwitchSettings& defaults) {
    Section("Stop by itself");
    Toggle("Stop the lag after some time (only for games other than Roblox)", lag.autoUnlag);
    ImGui::BeginDisabled(!lag.autoUnlag);
    SecondsRow("Stop after", lag.maxSeconds, defaults.maxSeconds, kLongestLag);
    IntRow("Then stay off for", lag.unlagMs, defaults.unlagMs);
    ImGui::EndDisabled();
}

void DrawOverlayPosition(LagSwitchSettings& lag, const LagSwitchSettings& defaults) {
    const int defaultX = platform::DefaultOverlayX();
    int x = lag.overlayX == defaults.overlayX ? defaultX : lag.overlayX;
    if (SliderRow("Left to right", x, defaultX, ScreenRange(SM_XVIRTUALSCREEN, SM_CXVIRTUALSCREEN))) {
        lag.overlayX = x;
    }
    SliderRow("Top to bottom", lag.overlayY, defaults.overlayY, ScreenRange(SM_YVIRTUALSCREEN, SM_CYVIRTUALSCREEN));
}

void DrawOverlay(LagSwitchSettings& lag, const LagSwitchSettings& defaults) {
    Section("Overlay");
    Toggle("Show the state on the screen", lag.overlay);
    ImGui::BeginDisabled(!lag.overlay);
    Toggle("Hide it while nothing is lagging", lag.overlayHideInactive);
    DrawOverlayPosition(lag, defaults);
    IntRow("Text size", lag.overlaySize, defaults.overlaySize, "", kTextSizeRange);
    Toggle("Background", lag.overlayBackground);
    ImGui::BeginDisabled(!lag.overlayBackground);
    ImGui::ColorEdit3("Background color", lag.overlayColor.data(), ImGuiColorEditFlags_NoInputs);
    ImGui::EndDisabled();
    ImGui::EndDisabled();
}

}

void LagSwitch(UiContext& context) {
    LagSwitchSettings& lag = context.settings.lagSwitch;
    const LagSwitchSettings defaults;
    Toggle("Press once to lag, press again to stop", lag.toggle);
    DrawDriver(context);
    DrawBlock(lag, context.Colors());
    DrawFakeLag(lag, defaults, context.Colors());
    DrawAutoStop(lag, defaults);
    DrawOverlay(lag, defaults);
    DrawOwnDriver(lag, context.Colors());
    HowToUse({
        "This blocks or delays the traffic of Roblox for a moment.",
        "The driver starts when you press the key for the first time. It needs admin rights, and ETU asks you before it restarts.",
    });
}

}