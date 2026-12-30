#include "ui/widgets.hpp"

#include "platform/system.hpp"

#include <imgui_internal.h>

namespace etu::ui {

namespace {

constexpr double kConfirmSeconds = 2.0;
constexpr ImVec4 kConfirmColor{1.0f, 0.83f, 0.2f, 1.0f};
constexpr ImVec4 kConfirmTextColor{0.0f, 0.0f, 0.0f, 1.0f};
constexpr ImGuiInputTextFlags kNumberFlags = ImGuiInputTextFlags_CharsDecimal | ImGuiInputTextFlags_CharsNoBlank;
constexpr float kLabelColumn = 270.0f;
constexpr float kNumberWidth = 90.0f;
constexpr float kTitleSize = 1.35f;
constexpr float kParagraphWidth = 760.0f;
constexpr float kChoiceWidth = 180.0f;
constexpr float kToggleBox = 17.0f;

float ToggleBoxSize() {
    return std::floor(Px(kToggleBox));
}

void StopEditing(ImGuiID item) {
    ImGuiContext& context = *ImGui::GetCurrentContext();
    if (context.ActiveId == item) {
        ImGui::ClearActiveID();
    }
    if (context.InputTextDeactivatedState.ID == item) {
        context.InputTextDeactivatedState.ID = 0;
    }
}

template <class T>
bool ApplyReset(T& value, const T& defaultValue) {
    if (!ResetRequested()) {
        return false;
    }
    value = defaultValue;
    return true;
}

void DefaultTooltip(const std::string& value) {
    Tooltip(("Default: " + value + "\nRight click to reset").c_str());
}

std::string Format(double value) {
    std::array<char, 32> buffer{};
    std::snprintf(buffer.data(), buffer.size(), "%.6g", value);
    return buffer.data();
}

float ParagraphEnd() {
    return ImGui::GetCursorPosX() + std::min(ImGui::GetContentRegionAvail().x, Px(kParagraphWidth));
}

void Unit(const char* unit) {
    if (*unit != '\0') {
        ImGui::SameLine(0.0f, ImGui::GetStyle().ItemInnerSpacing.x);
        MutedLabel(unit);
    }
}

}

void Label(const char* text) {
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(text);
}

void MutedLabel(const char* text) {
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    Label(text);
    ImGui::PopStyleColor();
}

void Paragraph(const char* text) {
    ImGui::PushTextWrapPos(ParagraphEnd());
    ImGui::TextUnformatted(text);
    ImGui::PopTextWrapPos();
}

void MutedParagraph(const char* text) {
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    Paragraph(text);
    ImGui::PopStyleColor();
}

void ColoredParagraph(const Color& color, const char* text) {
    ImGui::PushStyleColor(ImGuiCol_Text, ToVec(color));
    Paragraph(text);
    ImGui::PopStyleColor();
}

void Title(const char* text) {
    ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * kTitleSize);
    ImGui::TextUnformatted(text);
    ImGui::PopFont();
}

void Section(const char* text) {
    ImGui::Dummy(ImVec2(0.0f, Px(4.0f)));
    const ImVec2 start = ImGui::GetCursorScreenPos();
    const float width = ImGui::GetContentRegionAvail().x;
    const float line = BorderWidth();
    if (line > 0.0f) {
        ImGui::GetWindowDrawList()->AddRectFilled(start, ImVec2(start.x + width, start.y + line), ImGui::GetColorU32(ImGuiCol_Border));
    }
    ImGui::Dummy(ImVec2(0.0f, line + Px(2.0f)));
    ImGui::TextUnformatted(text);
}

void Tooltip(const char* text) {
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
        ImGui::SetTooltip("%s", text);
    }
}

void Link(const Palette& palette, const char* url) {
    ImGui::PushStyleColor(ImGuiCol_Text, ToVec(Mix(palette.accent, palette.text, 0.35f)));
    ImGui::TextUnformatted(url);
    ImGui::PopStyleColor();
    if (ImGui::IsItemHovered()) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        if (ImGui::IsItemClicked()) {
            platform::OpenLink(url);
        }
    }
}

void RowLabel(const char* label) {
    const float column = ImGui::GetCursorPosX() + Px(kLabelColumn);
    Label(label);
    ImGui::SameLine();
    ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX(), column));
}

bool ResetRequested() {
    if (!ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem) || !ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
        return false;
    }
    StopEditing(ImGui::GetItemID());
    return true;
}

float ToggleWidth(const char* label) {
    return ToggleBoxSize() + ImGui::GetStyle().ItemInnerSpacing.x + ImGui::CalcTextSize(label).x + 1.0f;
}

bool Toggle(const char* label, bool& value) {
    const ImGuiStyle& style = ImGui::GetStyle();
    const float box = ToggleBoxSize();
    const float textOffset = box + style.ItemInnerSpacing.x;
    const float wrap = std::max(1.0f, ImGui::GetContentRegionAvail().x - textOffset);
    const ImVec2 textSize = ImGui::CalcTextSize(label, nullptr, true, wrap);
    const ImVec2 corner = ImGui::GetCursorScreenPos();
    const ImVec2 size(textOffset + textSize.x, std::max(ImGui::GetFrameHeight(), textSize.y + style.FramePadding.y * 2.0f));
    const bool clicked = ImGui::InvisibleButton(label, size);
    if (clicked) {
        value = !value;
    }

    ImDrawList& canvas = *ImGui::GetWindowDrawList();
    const ImVec4 accent = ImGui::GetStyleColorVec4(ImGuiCol_CheckMark);
    const float boxTop = corner.y + std::floor(style.FramePadding.y + (ImGui::GetTextLineHeight() - box) * 0.5f);
    const ImVec2 boxStart(corner.x, boxTop);
    const ImVec2 boxEnd(corner.x + box, boxTop + box);
    const float rounding = std::min(style.FrameRounding, box * 0.3f);
    const ImGuiCol empty = ImGui::IsItemHovered() ? ImGuiCol_FrameBgHovered : ImGuiCol_FrameBg;
    canvas.AddRectFilled(boxStart, boxEnd, value ? ImGui::GetColorU32(accent) : ImGui::GetColorU32(empty), rounding);
    if (value) {
        const float inset = std::floor(box * 0.2f);
        const ImU32 mark = ImGui::GetColorU32(TextOn({accent.x, accent.y, accent.z, 1.0f}));
        ImGui::RenderCheckMark(&canvas, ImVec2(boxStart.x + inset, boxStart.y + inset), mark, box - inset * 2.0f);
    } else {
        canvas.AddRect(boxStart, boxEnd, ImGui::GetColorU32(ImGuiCol_TextDisabled), rounding);
    }
    canvas.AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(corner.x + textOffset, corner.y + style.FramePadding.y),
        ImGui::GetColorU32(ImGuiCol_Text), label, ImGui::FindRenderedTextEnd(label), wrap);
    return clicked;
}

bool IntField(const char* id, int& value, int defaultValue, float width, Range range) {
    ImGui::SetNextItemWidth(Px(width));
    const bool changed = ImGui::InputScalar(id, ImGuiDataType_S32, &value, nullptr, nullptr, "%d", kNumberFlags);
    if (changed) {
        value = std::clamp(value, range.low, range.high);
    }
    return ApplyReset(value, defaultValue) || changed;
}

bool DecimalField(const char* id, double& value, double defaultValue, float width, double low, double high) {
    ImGui::SetNextItemWidth(Px(width));
    const bool changed = ImGui::InputScalar(id, ImGuiDataType_Double, &value, nullptr, nullptr, "%.6g", kNumberFlags);
    if (changed) {
        value = std::isfinite(value) ? std::clamp(value, low, high) : defaultValue;
    }
    return ApplyReset(value, defaultValue) || changed;
}

bool TextField(const char* id, std::string& value, float width) {
    std::array<char, 512> buffer{};
    std::snprintf(buffer.data(), buffer.size(), "%s", value.c_str());
    ImGui::SetNextItemWidth(width);
    if (!ImGui::InputText(id, buffer.data(), buffer.size())) {
        return false;
    }
    value = buffer.data();
    return true;
}

bool IntRow(const char* label, int& value, int defaultValue, const char* unit, Range range) {
    ImGui::PushID(label);
    RowLabel(label);
    const bool changed = IntField("##value", value, defaultValue, kNumberWidth, range);
    DefaultTooltip(std::to_string(defaultValue));
    Unit(unit);
    ImGui::PopID();
    return changed;
}

bool DecimalRow(const char* label, double& value, double defaultValue, const char* unit, double low, double high) {
    ImGui::PushID(label);
    RowLabel(label);
    const bool changed = DecimalField("##value", value, defaultValue, kNumberWidth, low, high);
    DefaultTooltip(Format(defaultValue));
    Unit(unit);
    ImGui::PopID();
    return changed;
}

bool SecondsRow(const char* label, float& value, float defaultValue, float high) {
    double seconds = std::round(static_cast<double>(value) * 100.0) / 100.0;
    const bool changed = DecimalRow(label, seconds, defaultValue, "seconds", 0.0, high);
    if (changed) {
        value = static_cast<float>(seconds);
    }
    return changed;
}

bool SliderRow(const char* label, int& value, int defaultValue, Range range, const char* format) {
    ImGui::PushID(label);
    RowLabel(label);
    ImGui::SetNextItemWidth(Px(kChoiceWidth));
    const bool moved = ImGui::SliderInt("##slider", &value, range.low, range.high, format, ImGuiSliderFlags_AlwaysClamp);
    const bool changed = ApplyReset(value, defaultValue) || moved;
    DefaultTooltip(std::to_string(defaultValue));
    ImGui::PopID();
    return changed;
}

bool ChoiceRow(const char* label, int& value, int defaultValue, std::initializer_list<const char*> choices) {
    const int before = value;
    ImGui::PushID(label);
    RowLabel(label);
    ImGui::SetNextItemWidth(Px(kChoiceWidth));
    if (ImGui::BeginCombo("##choice", choices.begin()[value])) {
        int index = 0;
        for (const char* choice : choices) {
            if (ImGui::Selectable(choice, index == value)) {
                value = index;
            }
            ++index;
        }
        ImGui::EndCombo();
    } else {
        ApplyReset(value, defaultValue);
        DefaultTooltip(choices.begin()[defaultValue]);
    }
    ImGui::PopID();
    return value != before;
}

bool ConfirmButton::Draw(const char* id, const char* label, ImVec2 size) {
    const ImGuiID key = ImGui::GetID(id);
    const bool armed = armed_ == key && ImGui::GetTime() < armedUntil_;
    if (armed) {
        ImGui::PushStyleColor(ImGuiCol_Text, kConfirmTextColor);
        ImGui::PushStyleColor(ImGuiCol_Button, kConfirmColor);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, kConfirmColor);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, kConfirmColor);
    }
    ImGui::PushID(id);
    const bool clicked = ImGui::Button(label, size);
    ImGui::PopID();
    if (armed) {
        ImGui::PopStyleColor(4);
    }
    Tooltip("Click twice to confirm");
    if (!clicked) {
        return false;
    }
    armed_ = armed ? 0 : key;
    armedUntil_ = ImGui::GetTime() + kConfirmSeconds;
    return armed;
}

}