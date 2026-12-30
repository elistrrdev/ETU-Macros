#include "ui/profiles_menu.hpp"

#include "core/text.hpp"

namespace etu::ui {

namespace {

constexpr float kMenuWidth = 280.0f;
constexpr float kMaxMenuHeight = 320.0f;
constexpr int kMaxVisibleNames = 10;

float MenuHeight(std::size_t names) {
    const ImGuiStyle& style = ImGui::GetStyle();
    const auto visible = static_cast<float>(std::min(kMaxVisibleNames, static_cast<int>(names)));
    const float list = visible * ImGui::GetTextLineHeightWithSpacing() + style.WindowPadding.y * 2.0f;
    return std::min(ImGui::GetFrameHeightWithSpacing() + style.ItemSpacing.y * 4.0f + list, Px(kMaxMenuHeight));
}

}

void ProfilesMenu::Draw(UiContext& context, float buttonWidth) {
    if (ImGui::Button((context.profiles.Active() + "###profiles").c_str(), ImVec2(buttonWidth, 0.0f))) {
        open_ = !open_;
        editing_.clear();
        error_.clear();
    }
    const ImVec2 corner = ImGui::GetItemRectMin();
    const float right = ImGui::GetItemRectMax().x;
    Tooltip("Profiles");
    if (open_) {
        DrawPopup(context, ImVec2(right, corner.y));
    }
}

void ProfilesMenu::DrawPopup(UiContext& context, ImVec2 anchor) {
    const std::vector<std::string> names = context.profiles.Names();
    const float errorHeight = error_.empty() ? 0.0f : ImGui::GetTextLineHeightWithSpacing();
    const ImVec2 size(Px(kMenuWidth), MenuHeight(names.size()) + errorHeight);
    ImGui::SetNextWindowPos(ImVec2(anchor.x - size.x, anchor.y - size.y - Px(5.0f)));
    ImGui::SetNextWindowSize(size);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(Px(5.0f), Px(5.0f)));
    ImGui::Begin("##profiles", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize);
    DrawActions(context);
    ImGui::Separator();
    ImGui::BeginChild("names", ImVec2(0.0f, error_.empty() ? 0.0f : -errorHeight), ImGuiChildFlags_Borders);
    DrawList(context, names);
    ImGui::EndChild();
    if (!error_.empty()) {
        ColoredParagraph(context.Colors().error, error_.c_str());
    }
    ImGui::End();
    ImGui::PopStyleVar();
}

void ProfilesMenu::DrawActions(UiContext& context) {
    ProfileStore& profiles = context.profiles;
    const std::string active = profiles.Active();
    const ImVec2 size((ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f, 0.0f);
    if (ImGui::Button("Duplicate", size)) {
        profiles.SaveActive(context.settings);
        Load(context, profiles.Duplicate(profiles.Active()));
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(active == ProfileStore::kDefaultProfile);
    if (context.confirm.Draw(("delete" + active).c_str(), "Delete", size)) {
        profiles.Remove(active);
        context.settings = profiles.Load(ProfileStore::kDefaultProfile);
    }
    ImGui::EndDisabled();
}

void ProfilesMenu::DrawList(UiContext& context, const std::vector<std::string>& names) {
    for (const std::string& name : names) {
        ImGui::PushID(name.c_str());
        if (name == editing_) {
            DrawNameEditor(context, name);
            ImGui::PopID();
            continue;
        }
        const bool isDefault = name == ProfileStore::kDefaultProfile;
        const bool isActive = name == context.profiles.Active();
        const Color& color = isDefault ? context.Colors().textMuted : context.Colors().text;
        const std::string label = name + "###name";
        ImGui::PushStyleColor(ImGuiCol_Text, ToVec(color));
        if (ImGui::Selectable(label.c_str(), isActive, ImGuiSelectableFlags_AllowDoubleClick)) {
            error_.clear();
            if (!isDefault && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                editing_ = name;
                newName_ = name;
                focusEditor_ = true;
            } else if (!isActive) {
                Load(context, name);
            }
        }
        ImGui::PopStyleColor();
        if (!isDefault) {
            Tooltip("Double-click to rename");
        }
        ImGui::PopID();
    }
}

void ProfilesMenu::DrawNameEditor(UiContext& context, const std::string& name) {
    if (focusEditor_) {
        ImGui::SetKeyboardFocusHere();
    }
    std::array<char, 128> buffer{};
    std::snprintf(buffer.data(), buffer.size(), "%s", newName_.c_str());
    ImGui::SetNextItemWidth(-FLT_MIN);
    const bool entered = ImGui::InputText("##edit", buffer.data(), buffer.size(),
        ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll);
    newName_ = buffer.data();
    if (entered || (!focusEditor_ && ImGui::IsItemDeactivated())) {
        FinishRename(context, name);
    }
    focusEditor_ = false;
}

void ProfilesMenu::FinishRename(UiContext& context, const std::string& name) {
    const std::string wanted = Trim(newName_);
    error_.clear();
    if (wanted.empty()) {
        error_ = "Please enter a name.";
    } else if (wanted != name && !context.profiles.IsFree(wanted)) {
        error_ = "This name is already used.";
    } else if (wanted != name) {
        context.profiles.Rename(name, wanted);
    }
    editing_.clear();
}

void ProfilesMenu::Load(UiContext& context, const std::string& name) {
    context.profiles.SaveActive(context.settings);
    context.settings = context.profiles.Load(name);
}

}