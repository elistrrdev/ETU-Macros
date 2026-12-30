#include "ui/main_view.hpp"

#include "ui/bottom_bar.hpp"
#include "ui/category_bar.hpp"
#include "ui/macro_list.hpp"
#include "ui/macro_page.hpp"
#include "ui/settings_page.hpp"
#include "ui/top_bar.hpp"

namespace etu::ui {

namespace {

constexpr float kListWidth = 340.0f;
constexpr ImGuiWindowFlags kMainFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
    ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoBringToFrontOnFocus;
constexpr ImGuiWindowFlags kBarFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

template <class Content>
void Panel(const char* id, ImVec2 position, ImVec2 size, const Color& color, ImVec2 padding, ImGuiWindowFlags flags,
    const Content& content) {
    if (size.x < 1.0f || size.y < 1.0f) {
        return;
    }
    ImGui::SetCursorPos(position);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ToVec(color));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, padding);
    ImGui::BeginChild(id, size, ImGuiChildFlags_AlwaysUseWindowPadding, flags);
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
    content();
    ImGui::EndChild();
}

}

void MainView::Draw() {
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
    ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ToVec(context_.Colors().border));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::Begin("##main", nullptr, kMainFlags);
    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor();
    DrawPanels();
    popups_.Draw(context_);
    ImGui::End();
    context_.keyBinder.EndFrame();
}

void MainView::DrawPanels() {
    const Palette colors = context_.Colors();
    const ImVec2 screen = ImGui::GetIO().DisplaySize;
    const ImVec2 padding = ImGui::GetStyle().WindowPadding;
    const float line = BorderWidth();

    const TopBar topBar(context_, screen.x);
    const float top = std::floor(topBar.Height());
    const float bottom = std::floor(BottomBarHeight());
    const float list = std::floor(Px(kListWidth));
    const float middle = screen.y - top - bottom - line * 2.0f;
    const float categories = std::floor(CategoryBarHeight(list));

    Panel("top", ImVec2(0.0f, 0.0f), ImVec2(screen.x, top), colors.panel, padding, kBarFlags, [&] { topBar.Draw(); });
    Panel("categories", ImVec2(0.0f, top + line), ImVec2(list, categories), colors.panel, padding, kBarFlags,
        [&] { DrawCategoryBar(context_); });
    Panel("list", ImVec2(0.0f, top + categories + line * 2.0f), ImVec2(list, middle - categories - line), colors.panel,
        ImVec2(0.0f, 0.0f), 0,
        [&] { DrawMacroList(context_); });

    const char* page = context_.settingsOpen ? "settings" : "page";
    const ImVec2 pagePadding(Px(20.0f), Px(16.0f));
    Panel(page, ImVec2(list + line, top + line), ImVec2(screen.x - list - line, middle), colors.background, pagePadding, 0, [&] {
        if (context_.settingsOpen) {
            DrawSettingsPage(context_);
        } else {
            DrawMacroPage(context_);
        }
    });
    Panel("bottom", ImVec2(0.0f, screen.y - bottom), ImVec2(screen.x, bottom), colors.panel, padding, kBarFlags,
        [&] { DrawBottomBar(context_, profilesMenu_); });
}

}