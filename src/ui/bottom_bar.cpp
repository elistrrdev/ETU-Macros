#include "ui/bottom_bar.hpp"

namespace etu::ui {

namespace {

constexpr float kProfileWidth = 210.0f;
constexpr const char* kResetLabel = "Reset macro";
constexpr const char* kSettingsLabel = "Settings";
constexpr const char* kBackLabel = "Back to macros";

float ButtonWidth(const char* label) {
    return ImGui::CalcTextSize(label).x + ImGui::GetStyle().FramePadding.x * 2.0f;
}

void DrawUpdate(UiContext& context, const Updater::Status& update) {
    switch (update.state) {
    case Updater::State::Downloading:
        MutedLabel(("Downloading version " + update.version + "...").c_str());
        break;
    case Updater::State::Ready:
        if (ImGui::Button(("Restart with version " + update.version).c_str())) {
            context.shared.restartForUpdate.store(true, std::memory_order_release);
        }
        Tooltip("The new version is ready. ETU restarts by itself when Roblox is closed, or now when you click here.");
        break;
    default:
        MutedLabel(("Update to version " + update.version + " failed").c_str());
        Tooltip(update.error);
        break;
    }
}

void DrawStatus(UiContext& context) {
    const Updater::Status update = context.updater.Current();
    if (update.state != Updater::State::Idle) {
        DrawUpdate(context, update);
        return;
    }
    const bool found = context.shared.robloxFound.load(std::memory_order_acquire);
    MutedLabel(found ? "Roblox is running" : "Roblox is not running");
}

}

float BottomBarHeight() {
    return ImGui::GetFrameHeight() + ImGui::GetStyle().WindowPadding.y * 2.0f;
}

void DrawBottomBar(UiContext& context, ProfilesMenu& profilesMenu) {
    DrawStatus(context);

    const float spacing = ImGui::GetStyle().ItemSpacing.x;
    const char* settingsLabel = context.settingsOpen ? kBackLabel : kSettingsLabel;
    float buttons = ButtonWidth(settingsLabel) + spacing + Px(kProfileWidth);
    if (!context.settingsOpen) {
        buttons += ButtonWidth(kResetLabel) + spacing;
    }
    ImGui::SameLine(ImGui::GetWindowWidth() - ImGui::GetStyle().WindowPadding.x - buttons);
    if (!context.settingsOpen) {
        const int instance = context.InstanceOf(context.Selected());
        const std::string id = InstanceTitle(context.Selected(), instance);
        if (context.confirm.Draw(id.c_str(), kResetLabel, ImVec2(0.0f, 0.0f))) {
            ResetMacro(context.settings, context.Selected(), instance);
        }
        ImGui::SameLine();
    }
    if (ImGui::Button(settingsLabel)) {
        context.settingsOpen = !context.settingsOpen;
    }
    ImGui::SameLine();
    profilesMenu.Draw(context, Px(kProfileWidth));
}

}