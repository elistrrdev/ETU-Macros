#include "ui/popups.hpp"

namespace etu::ui {

namespace {

constexpr const char* kAdminTitle = "Admin rights needed";
constexpr const char* kErrorTitle = "ETU Macros Settings";
constexpr float kAdminWidth = 640.0f;
constexpr float kErrorWidth = 560.0f;
constexpr ImGuiWindowFlags kPopupFlags = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings;

template <class Content>
void CenteredPopup(const char* title, float width, const Content& content) {
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(Px(width), 0.0f), ImGuiCond_Always);
    if (ImGui::BeginPopupModal(title, nullptr, kPopupFlags)) {
        content();
        ImGui::EndPopup();
    }
}

bool ClosingButton(const char* label) {
    const bool clicked = ImGui::Button(label);
    if (clicked) {
        ImGui::CloseCurrentPopup();
    }
    return clicked;
}

}

void Popups::Draw(UiContext& context) {
    DrawAdminPopup(context);
    DrawErrorPopup(context);
}

void Popups::DrawAdminPopup(UiContext& context) {
    bool& skip = context.profiles.preferences.skipAdminPopup;
    if (context.shared.adminNeeded.exchange(false, std::memory_order_acq_rel)) {
        if (skip) {
            context.shared.restartAsAdmin.store(true, std::memory_order_release);
        } else {
            ImGui::OpenPopup(kAdminTitle);
        }
    }
    CenteredPopup(kAdminTitle, kAdminWidth, [&] {
        Paragraph("The lag switch uses the WinDivert driver, and Windows only starts it with admin rights.");
        Paragraph("ETU will restart as admin. While the lag switch is on, the files WinDivert.dll and WinDivert64.sys are beside the ETU program.");
        Toggle("Do not ask me again", skip);
        if (ClosingButton("Restart as admin")) {
            context.shared.restartAsAdmin.store(true, std::memory_order_release);
        }
        ImGui::SameLine();
        ClosingButton("Not now");
    });
}

void Popups::DrawErrorPopup(UiContext& context) {
    const std::string& error = context.profiles.Error();
    if (error != shownError_) {
        shownError_ = error;
        if (!error.empty()) {
            ImGui::OpenPopup(kErrorTitle);
        }
    }
    CenteredPopup(kErrorTitle, kErrorWidth, [&] {
        Paragraph(shownError_.c_str());
        ClosingButton("OK");
    });
}

}