#include "ui/top_bar.hpp"

namespace etu::ui {

namespace {

constexpr float kGap = 26.0f;
constexpr const char* kMacrosHelp = "Turns every macro on or off at once. Anti-AFK stays on.";
constexpr const char* kRobloxOnlyHelp =
    "Macros only work while the Roblox window is in front.\nThis counts for every macro. Anti-AFK is not affected.";
constexpr const char* kAntiAfkHelp =
    "Presses a key when you did nothing in Roblox for a while.\n"
    "If Roblox is not in front, it is brought to the front for a moment and clicked once.\nThe key and the time are in the settings.";
constexpr const char* kCamFixHelp = "Turn this on for games that use the cam-fix module.";

}

TopBar::TopBar(UiContext& context, float width) {
    Settings& settings = context.settings;
    GlobalSettings& global = settings.global;
    AddToggle("Macros on", global.macrosEnabled, kMacrosHelp);
    AddToggle("Only work inside Roblox", global.robloxOnly, kRobloxOnlyHelp);
    AddToggle("Anti-AFK", settings.antiAfk.enabled, kAntiAfkHelp);
    AddField("Sensitivity", 70.0f, [&settings] {
        if (DecimalField("##sensitivity", settings.global.sensitivity, GlobalSettings{}.sensitivity, 70.0f, 0.0, 100.0)) {
            ApplySensitivity(settings);
        }
        Tooltip("Your Roblox sensitivity, from 0 to 4.\nRight click to reset.");
    });
    AddField("FPS", 60.0f, [&global] {
        IntField("##fps", global.fps, GlobalSettings{}.fps, 60.0f, {1, 10000});
        Tooltip("Your FPS in Roblox.\nRight click to reset.");
    });
    AddToggle("Cam-Fix", global.camFix, kCamFixHelp, [&settings] { ApplyCamFix(settings); });
    BreakIntoRows(width - ImGui::GetStyle().WindowPadding.x * 2.0f);
}

void TopBar::AddToggle(const char* label, bool& value, const char* help, std::function<void()> changed) {
    items_.push_back({ToggleWidth(label), [label, &value, help, changed = std::move(changed)] {
        const bool clicked = Toggle(label, value);
        Tooltip(help);
        if (clicked && changed) {
            changed();
        }
    }});
}

void TopBar::AddField(const char* label, float width, std::function<void()> draw) {
    const float total = ImGui::CalcTextSize(label).x + ImGui::GetStyle().ItemSpacing.x + Px(width);
    items_.push_back({total, [label, draw = std::move(draw)] {
        MutedLabel(label);
        ImGui::SameLine();
        draw();
    }});
}

void TopBar::BreakIntoRows(float width) {
    float used = 0.0f;
    for (Item& item : items_) {
        if (used > 0.0f && used + Px(kGap) + item.width > width) {
            item.startsRow = true;
            used = 0.0f;
            ++rows_;
        }
        used += (used > 0.0f ? Px(kGap) : 0.0f) + item.width;
    }
}

float TopBar::Height() const {
    const ImGuiStyle& style = ImGui::GetStyle();
    const auto rows = static_cast<float>(rows_);
    return rows * ImGui::GetFrameHeight() + (rows - 1.0f) * style.ItemSpacing.y + style.WindowPadding.y * 2.0f;
}

void TopBar::Draw() const {
    bool first = true;
    for (const Item& item : items_) {
        if (!first && !item.startsRow) {
            ImGui::SameLine(0.0f, Px(kGap));
        }
        item.draw();
        first = false;
    }
}

}