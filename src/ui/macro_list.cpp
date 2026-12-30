#include "ui/macro_list.hpp"

#include "core/macro_order.hpp"

namespace etu::ui {

namespace {

constexpr const char* kDragPayload = "ETU_MACRO";
constexpr float kPaddingX = 12.0f;

struct RowColors {
    ImVec4 title;
    ImVec4 key;
};

RowColors ColorsOf(const Palette& palette, bool enabled, bool selected) {
    if (selected) {
        const ImVec4 text = TextOn(palette.accent);
        return {text, text};
    }
    return {ToVec(enabled ? palette.text : palette.textMuted), ToVec(palette.textMuted)};
}

void DrawBackground(const Palette& palette, ImVec2 start, ImVec2 end, bool selected) {
    ImDrawList& canvas = *ImGui::GetWindowDrawList();
    if (selected) {
        canvas.AddRectFilled(start, end, ImGui::GetColorU32(ToVec(palette.accent)));
    } else if (ImGui::IsItemHovered()) {
        canvas.AddRectFilled(start, end, ImGui::GetColorU32(ToVec(Mix(palette.panel, palette.text, 0.07f))));
    }
    if (const float line = BorderWidth(); line > 0.0f) {
        const ImU32 color = ImGui::GetColorU32(ToVec(Mix(palette.panel, palette.border, 0.6f)));
        canvas.AddRectFilled(ImVec2(start.x, end.y - line), end, color);
    }
}

void DrawRow(UiContext& context, MacroId id, int instance) {
    const Palette& palette = context.Colors();
    Trigger& trigger = TriggerOf(context.settings, id, instance);
    const bool selected = context.IsSelected(id, instance);
    const std::string title = instance == 0 ? InfoOf(id).title : InstanceTitle(id, instance);
    const std::string key = trigger.enabled ? HotkeyName(trigger.key) : "off";

    const ImVec2 size(ImGui::GetContentRegionAvail().x, ImGui::GetFrameHeight() + BorderWidth());
    if (ImGui::InvisibleButton("##row", size)) {
        context.Select(id, instance);
    }
    if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
        trigger.enabled = !trigger.enabled;
    }
    const ImVec2 start = ImGui::GetItemRectMin();
    const ImVec2 end = ImGui::GetItemRectMax();
    DrawBackground(palette, start, end, selected);

    const RowColors colors = ColorsOf(palette, trigger.enabled, selected);
    const float padding = Px(kPaddingX);
    const float top = start.y + ImGui::GetStyle().FramePadding.y;
    const float keyStart = end.x - padding - ImGui::CalcTextSize(key.c_str()).x;
    ImDrawList& canvas = *ImGui::GetWindowDrawList();
    canvas.AddText(ImVec2(keyStart, top), ImGui::GetColorU32(colors.key), key.c_str());
    canvas.PushClipRect(start, ImVec2(keyStart - padding * 0.5f, end.y), true);
    canvas.AddText(ImVec2(start.x + padding, top), ImGui::GetColorU32(colors.title), title.c_str());
    canvas.PopClipRect();
}

void HandleReorder(Settings& settings, std::size_t position) {
    if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceNoPreviewTooltip)) {
        ImGui::SetDragDropPayload(kDragPayload, &position, sizeof(position));
        ImGui::EndDragDropSource();
    }
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload(kDragPayload)) {
            const std::size_t source = *static_cast<const std::size_t*>(payload->Data);
            std::swap(settings.order[source], settings.order[position]);
        }
        ImGui::EndDragDropTarget();
    }
}

void DrawResetOrder(UiContext& context) {
    if (HasDefaultOrder(context.settings, context.category)) {
        return;
    }
    const ImVec2 padding = ImGui::GetStyle().WindowPadding;
    ImGui::SetCursorPos(ImVec2(padding.x, ImGui::GetCursorPosY() + padding.y));
    if (context.confirm.Draw("order", "Reset order", ImVec2(0.0f, 0.0f))) {
        ResetOrder(context.settings, context.category);
    }
    ImGui::Dummy(ImVec2(0.0f, padding.y - ImGui::GetStyle().ItemSpacing.y));
}

}

void DrawMacroList(UiContext& context) {
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));
    const auto order = context.settings.order;
    for (std::size_t position = 0; position < order.size(); ++position) {
        const auto id = static_cast<MacroId>(order[position]);
        if (InfoOf(id).category != context.category) {
            continue;
        }
        ImGui::PushID(order[position]);
        for (int instance = 0; instance < InstanceCount(context.settings, id); ++instance) {
            ImGui::PushID(instance);
            DrawRow(context, id, instance);
            if (instance == 0) {
                HandleReorder(context.settings, position);
            }
            ImGui::PopID();
        }
        ImGui::PopID();
    }
    ImGui::PopStyleVar();
    DrawResetOrder(context);
}

}