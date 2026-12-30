#include "ui/macro_page.hpp"

#include "ui/pages/pages.hpp"

namespace etu::ui {

namespace {

using PageFunction = void (*)(UiContext&);

constexpr std::array<PageFunction, kMacroCount> kPages{
    pages::Freeze,
    pages::ItemDesync,
    pages::HighJump,
    pages::Speedglitch,
    pages::ItemUnequip,
    pages::PressKey,
    pages::Wallhop,
    pages::WallessLhj,
    pages::ItemClip,
    pages::LaughClip,
    pages::WallWalk,
    pages::SpamKey,
    pages::LedgeBounce,
    pages::Bunnyhop,
    pages::FloorBounce,
    pages::LagSwitch,
    pages::PrisonWindow,
    pages::PrisonTable,
    pages::PrisonBleachers,
    pages::PrisonBenchPress,
};

void DrawHeading(UiContext& context, MacroId id, int instance) {
    const bool numbered = InstanceCount(context.settings, id) > 1;
    Title(numbered ? InstanceTitle(id, instance).c_str() : InfoOf(id).title);
    MutedParagraph(InfoOf(id).description);
    ImGui::Dummy(ImVec2(0.0f, Px(4.0f)));
}

void DrawTrigger(UiContext& context, MacroId id, Trigger& trigger) {
    RowLabel("Keybind");
    context.keyBinder.Draw("trigger", trigger.key, DefaultKey(id));
    Toggle("Enabled", trigger.enabled);
}

void DrawInstanceButtons(UiContext& context, MacroId id) {
    int& instance = context.InstanceOf(id);
    const int count = InstanceCount(context.settings, id);
    if (ImGui::Button("Add another")) {
        AddInstance(context.settings, id);
    }
    if (count > 1) {
        ImGui::SameLine();
        const char* label = instance == 0 ? "Remove last" : "Remove this one";
        if (context.confirm.Draw("remove", label, ImVec2(0.0f, 0.0f))) {
            RemoveInstance(context.settings, id, instance == 0 ? count - 1 : instance);
            instance = std::min(instance, InstanceCount(context.settings, id) - 1);
        }
    }
}

}

void DrawMacroPage(UiContext& context) {
    const MacroId id = context.Selected();
    int& instance = context.InstanceOf(id);
    instance = std::clamp(instance, 0, InstanceCount(context.settings, id) - 1);

    ImGui::PushID(static_cast<int>(id));
    ImGui::PushID(instance);
    DrawHeading(context, id, instance);
    DrawTrigger(context, id, TriggerOf(context.settings, id, instance));
    if (HasInstances(id)) {
        DrawInstanceButtons(context, id);
    }
    kPages[static_cast<std::size_t>(id)](context);
    ImGui::PopID();
    ImGui::PopID();
}

}