#include "ui/category_bar.hpp"

namespace etu::ui {

namespace {

float ButtonWidth(Category category) {
    return ImGui::CalcTextSize(CategoryTitle(category)).x + ImGui::GetStyle().FramePadding.x * 2.0f;
}

template <class Place>
int PlaceButtons(float width, const Place& place) {
    const float gap = ImGui::GetStyle().ItemSpacing.x;
    float used = 0.0f;
    int rows = 1;
    for (int index = 0; index < kCategoryCount; ++index) {
        const auto category = static_cast<Category>(index);
        const float button = ButtonWidth(category);
        const bool startsRow = index > 0 && used + gap + button > width;
        rows += startsRow ? 1 : 0;
        used = index == 0 || startsRow ? button : used + gap + button;
        place(category, index > 0 && !startsRow);
    }
    return rows;
}

void DrawButton(UiContext& context, Category category) {
    const Palette& palette = context.Colors();
    const bool shown = context.category == category;
    ImGui::PushStyleColor(ImGuiCol_Text, ToVec(shown ? palette.text : palette.textMuted));
    ImGui::PushStyleColor(ImGuiCol_Button, ToVec(shown ? palette.button : palette.panel));
    if (ImGui::Button(CategoryTitle(category))) {
        context.category = category;
    }
    ImGui::PopStyleColor(2);
}

}

float CategoryBarHeight(float width) {
    const ImGuiStyle& style = ImGui::GetStyle();
    const auto rows = static_cast<float>(PlaceButtons(width - style.WindowPadding.x * 2.0f, [](Category, bool) {}));
    return rows * ImGui::GetFrameHeight() + (rows - 1.0f) * style.ItemSpacing.y + style.WindowPadding.y * 2.0f;
}

void DrawCategoryBar(UiContext& context) {
    PlaceButtons(ImGui::GetContentRegionAvail().x, [&context](Category category, bool sameRow) {
        if (sameRow) {
            ImGui::SameLine();
        }
        DrawButton(context, category);
    });
}

}