#include "ui/settings_page.hpp"

#include "core/version.hpp"
#include "platform/resource_ids.hpp"
#include "platform/system.hpp"

namespace etu::ui {

namespace {

constexpr const char* kDefaultProcess = "RobloxPlayerBeta.exe";
constexpr ImGuiColorEditFlags kSwatchFlags = ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoAlpha;

struct ColorEntry {
    const char* label;
    Color Palette::*color;
};

constexpr std::array<ColorEntry, 11> kColorEntries{{
    {"Accent", &Palette::accent},
    {"Borders", &Palette::border},
    {"Background", &Palette::background},
    {"List and bars", &Palette::panel},
    {"Input fields", &Palette::field},
    {"Buttons", &Palette::button},
    {"Text", &Palette::text},
    {"Quiet text", &Palette::textMuted},
    {"Good", &Palette::success},
    {"Warning", &Palette::warning},
    {"Error", &Palette::error},
}};

void KeyRow(UiContext& context, const char* label, Hotkey& key, Hotkey defaultKey) {
    RowLabel(label);
    context.keyBinder.Draw(label, key, defaultKey);
}

void DrawWindowSettings(GlobalSettings& global) {
    Title("Window");
    Toggle("Always on top", global.alwaysOnTop);
    int opacity = static_cast<int>(std::lround(global.opacity));
    if (SliderRow("Opacity", opacity, 100, {20, 100}, "%d%%")) {
        global.opacity = static_cast<float>(opacity);
    }
}

void DrawRobloxSettings(UiContext& context) {
    GlobalSettings& global = context.settings.global;
    Section("Roblox");
    RowLabel("Roblox program name");
    if (TextField("##process", global.processName, Px(230.0f))) {
        std::erase(global.processName, ' ');
    }
    ImGui::SameLine();
    if (ImGui::Button("Default")) {
        global.processName = kDefaultProcess;
    }
    IntRow("Windows display scale", global.displayScale, 100, "%", {10, 500});
    KeyRow(context, "Shiftlock key", global.shiftLockKey, GlobalSettings{}.shiftLockKey);
    Toggle("Zoom in instead of using shiftlock", global.zoomInsteadOfShift);
    ImGui::BeginDisabled(!global.zoomInsteadOfShift);
    Toggle("Zoom out instead of in", global.zoomReverse);
    ImGui::EndDisabled();
}

void DrawAntiAfkSettings(UiContext& context) {
    AntiAfkSettings& antiAfk = context.settings.antiAfk;
    Section("Anti-AFK");
    KeyRow(context, "Key to press", antiAfk.key, AntiAfkSettings{}.key);
    IntRow("Time between presses", antiAfk.minutes, AntiAfkSettings{}.minutes, "minutes", {1, 1440});
    Toggle("Press the key twice", antiAfk.doublePress);
}

void DrawChatSettings(UiContext& context) {
    GlobalSettings& global = context.settings.global;
    Section("Chat");
    Toggle("Hold back macros on normal keys while you type in Roblox", global.pauseWhileTyping);
    Toggle("Always open the chat with / (most stable)", global.forceSlashChat);
    ImGui::BeginDisabled(global.forceSlashChat);
    KeyRow(context, "Own chat key", global.chatKey, GlobalSettings{}.chatKey);
    ImGui::EndDisabled();
    Toggle("Unicode typing (works with every keyboard language, some anticheats block it)", global.unicodeTyping);
    IntRow("Delay between typed letters", global.typingDelayMs, GlobalSettings{}.typingDelayMs);
}

void DrawUpdateSettings(Preferences& preferences) {
    Section("Updates");
    Toggle("Look for a new version at every start and install it", preferences.searchUpdates);
}

void DrawGeneral(UiContext& context) {
    DrawWindowSettings(context.settings.global);
    DrawRobloxSettings(context);
    DrawAntiAfkSettings(context);
    DrawChatSettings(context);
    DrawUpdateSettings(context.profiles.preferences);
}

void DrawPresets(Palette& colors) {
    const Preset* current = FindPreset(colors);
    RowLabel("Color preset");
    ImGui::SetNextItemWidth(Px(180.0f));
    if (!ImGui::BeginCombo("##preset", current ? current->name : "Custom")) {
        return;
    }
    for (const Preset& preset : ColorPresets()) {
        ImGui::PushID(preset.name);
        const float side = ImGui::GetTextLineHeight();
        ImGui::ColorButton("##background", ToVec(preset.colors.background), ImGuiColorEditFlags_NoTooltip, ImVec2(side, side));
        ImGui::SameLine(0.0f, 0.0f);
        ImGui::ColorButton("##accent", ToVec(preset.colors.accent), ImGuiColorEditFlags_NoTooltip, ImVec2(side, side));
        ImGui::SameLine();
        if (ImGui::Selectable(preset.name, &preset == current)) {
            colors = preset.colors;
        }
        ImGui::PopID();
    }
    ImGui::EndCombo();
}

void DrawColors(Palette& colors) {
    constexpr std::size_t kColumns = 3;
    const float start = ImGui::GetCursorPosX();
    for (std::size_t index = 0; index < kColorEntries.size(); ++index) {
        const std::size_t column = index % kColumns;
        if (column != 0) {
            ImGui::SameLine();
            ImGui::SetCursorPosX(start + static_cast<float>(column) * Px(180.0f));
        }
        ImGui::ColorEdit3(kColorEntries[index].label, (colors.*kColorEntries[index].color).data(), kSwatchFlags);
    }
}

void DrawDesign(UiContext& context) {
    Design& design = context.profiles.preferences.design;
    Title("Colors");
    DrawPresets(design.colors);
    MutedParagraph("Click a color to change it.");
    DrawColors(design.colors);

    const Design defaults;
    Section("Shape");
    ChoiceRow("Borders", design.border, defaults.border, {"None", "Thin", "Medium", "Thick"});
    SliderRow("Corner rounding", design.rounding, defaults.rounding, {0, kMaxRounding});
    ChoiceRow("Spacing", design.spacing, defaults.spacing, {"Compact", "Normal", "Roomy"});
    ChoiceRow("Text size", design.textSize, defaults.textSize, {"Small", "Normal", "Large"});

    ImGui::Dummy(ImVec2(0.0f, Px(6.0f)));
    if (context.confirm.Draw("design", "Reset design", ImVec2(0.0f, 0.0f))) {
        design = Design{};
    }
}

void DrawTextFile(const char* title, int resource) {
    if (!ImGui::CollapsingHeader(title)) {
        return;
    }
    std::string_view text = platform::EmbeddedFile(resource);
    ImGui::PushTextWrapPos(0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));
    while (!text.empty()) {
        const std::string_view line = text.substr(0, text.find('\n'));
        ImGui::TextUnformatted(line.data(), line.data() + line.size());
        text.remove_prefix(std::min(line.size() + 1, text.size()));
    }
    ImGui::PopStyleVar();
    ImGui::PopTextWrapPos();
}

void DrawAbout(UiContext& context) {
    const Palette& colors = context.Colors();
    Title(kAppName);
    MutedParagraph((std::string("Version ") + kVersion).c_str());
    Paragraph("The only official source:");
    Link(colors, kSourceUrl);
    Paragraph("ETU works from the outside. It never reads or changes the memory of Roblox.");

    Section("Licenses");
    MutedParagraph("Copyright (c) 2026 elistrrdev. All rights reserved. The Lag Switch uses WinDivert, which is covered by the GNU LGPL.");
    DrawTextFile("ETU Macros license", resources::kLicense);
    DrawTextFile("Parts from other people", resources::kNotices);
    DrawTextFile("WinDivert license", resources::kWinDivertLicense);
}

void DrawTab(UiContext& context, const char* title, void (*content)(UiContext&)) {
    if (ImGui::BeginTabItem(title)) {
        ImGui::Dummy(ImVec2(0.0f, Px(4.0f)));
        content(context);
        ImGui::EndTabItem();
    }
}

}

void DrawSettingsPage(UiContext& context) {
    if (ImGui::BeginTabBar("tabs", ImGuiTabBarFlags_DrawSelectedOverline)) {
        DrawTab(context, "General", DrawGeneral);
        DrawTab(context, "Design", DrawDesign);
        DrawTab(context, "About", DrawAbout);
        ImGui::EndTabBar();
    }
}

}