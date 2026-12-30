#include "ui/style.hpp"

namespace etu::ui {

namespace {

constexpr std::array<float, kLargestSize + 1> kTextSizes{18.0f, 20.0f, 22.0f};
constexpr std::array<float, kLargestSize + 1> kRowHeights{24.0f, 28.0f, 32.0f};
constexpr std::array<float, kLargestSize + 1> kRowGaps{4.0f, 7.0f, 11.0f};

void ApplyColors(ImGuiStyle& style, const Palette& palette) {
    const auto towardsText = [&palette](const Color& color, float amount) { return ToVec(Mix(color, palette.text, amount)); };
    const ImVec4 background = ToVec(palette.background);
    const ImVec4 panel = ToVec(palette.panel);
    const ImVec4 field = ToVec(palette.field);
    const ImVec4 button = ToVec(palette.button);
    const ImVec4 buttonHovered = towardsText(palette.button, 0.1f);
    const ImVec4 buttonHeld = towardsText(palette.button, 0.2f);
    const ImVec4 accent = ToVec(palette.accent);
    const ImVec4 border = ToVec(palette.border);
    ImVec4* colors = style.Colors;

    colors[ImGuiCol_Text] = ToVec(palette.text);
    colors[ImGuiCol_TextDisabled] = ToVec(palette.textMuted);
    colors[ImGuiCol_InputTextCursor] = ToVec(palette.text);
    colors[ImGuiCol_TextSelectedBg] = ToVec(Mix(palette.field, palette.accent, 0.5f));
    colors[ImGuiCol_WindowBg] = background;
    colors[ImGuiCol_ChildBg] = background;
    colors[ImGuiCol_PopupBg] = panel;
    colors[ImGuiCol_Border] = border;
    colors[ImGuiCol_BorderShadow] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
    colors[ImGuiCol_FrameBg] = field;
    colors[ImGuiCol_FrameBgHovered] = towardsText(palette.field, 0.06f);
    colors[ImGuiCol_FrameBgActive] = towardsText(palette.field, 0.1f);
    colors[ImGuiCol_TitleBg] = panel;
    colors[ImGuiCol_TitleBgActive] = panel;
    colors[ImGuiCol_TitleBgCollapsed] = panel;
    colors[ImGuiCol_ScrollbarBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
    colors[ImGuiCol_ScrollbarGrab] = button;
    colors[ImGuiCol_ScrollbarGrabHovered] = buttonHovered;
    colors[ImGuiCol_ScrollbarGrabActive] = buttonHeld;
    colors[ImGuiCol_CheckMark] = accent;
    colors[ImGuiCol_SliderGrab] = accent;
    colors[ImGuiCol_SliderGrabActive] = accent;
    colors[ImGuiCol_Button] = button;
    colors[ImGuiCol_ButtonHovered] = buttonHovered;
    colors[ImGuiCol_ButtonActive] = buttonHeld;
    colors[ImGuiCol_Header] = button;
    colors[ImGuiCol_HeaderHovered] = buttonHovered;
    colors[ImGuiCol_HeaderActive] = buttonHeld;
    colors[ImGuiCol_Separator] = border;
    colors[ImGuiCol_SeparatorHovered] = border;
    colors[ImGuiCol_SeparatorActive] = border;
    colors[ImGuiCol_Tab] = background;
    colors[ImGuiCol_TabHovered] = buttonHovered;
    colors[ImGuiCol_TabSelected] = button;
    colors[ImGuiCol_TabSelectedOverline] = accent;
    colors[ImGuiCol_TabDimmed] = background;
    colors[ImGuiCol_TabDimmedSelected] = button;
    colors[ImGuiCol_TabDimmedSelectedOverline] = accent;
    colors[ImGuiCol_NavCursor] = accent;
    colors[ImGuiCol_DragDropTarget] = accent;
    colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.5f);
}

}

ImVec4 ToVec(const Color& color) {
    return {color[0], color[1], color[2], color[3]};
}

ImVec4 TextOn(const Color& color) {
    return IsDark(color) ? ImVec4(1.0f, 1.0f, 1.0f, 1.0f) : ImVec4(0.0f, 0.0f, 0.0f, 1.0f);
}

float Px(float value) {
    return value * ImGui::GetStyle().FontScaleDpi;
}

float BorderWidth() {
    return ImGui::GetStyle().ChildBorderSize;
}

void ApplyStyle(const Design& design, float scale) {
    const float textSize = kTextSizes[static_cast<std::size_t>(design.textSize)];
    const float rowHeight = kRowHeights[static_cast<std::size_t>(design.spacing)];
    const float rowGap = kRowGaps[static_cast<std::size_t>(design.spacing)];
    const float border = std::ceil(static_cast<float>(design.border) * scale);
    const auto rounding = static_cast<float>(design.rounding);

    ImGuiStyle style;
    style.WindowPadding = ImVec2(12.0f, 10.0f);
    style.FramePadding = ImVec2(9.0f, (rowHeight - textSize) * 0.5f);
    style.ItemSpacing = ImVec2(9.0f, rowGap);
    style.ItemInnerSpacing = ImVec2(7.0f, 5.0f);
    style.ScrollbarSize = 13.0f;
    style.WindowRounding = rounding;
    style.PopupRounding = rounding;
    style.FrameRounding = rounding;
    style.ScrollbarRounding = rounding;
    style.GrabRounding = rounding;
    style.TabRounding = rounding;
    style.ScaleAllSizes(scale);
    style.WindowBorderSize = border;
    style.ChildBorderSize = border;
    style.PopupBorderSize = std::max(1.0f, border);
    style.FrameBorderSize = border;
    style.TabBarBorderSize = border;
    style.TabBarOverlineSize = std::ceil(2.0f * scale);
    style.FontSizeBase = textSize;
    style.FontScaleDpi = scale;
    ApplyColors(style, design.colors);
    ImGui::GetStyle() = style;
}

}