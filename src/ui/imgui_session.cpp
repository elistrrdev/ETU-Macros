#include "ui/imgui_session.hpp"

#include "ui/font.hpp"
#include "ui/style.hpp"

#include <imgui.h>
#include <imgui_impl_opengl3.h>
#include <imgui_internal.h>

namespace etu::ui {

namespace {

void SkipModalFade() {
    ImGuiContext& context = *ImGui::GetCurrentContext();
    context.DimBgRatio = ImGui::GetTopMostPopupModal() ? 1.0f : 0.0f;
}

}

ImGuiSession::ImGuiSession() {
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    io.BackendPlatformName = "etu_win32";
    io.BackendFlags |= ImGuiBackendFlags_HasMouseCursors;
    io.ConfigInputTextCursorBlink = false;
    LoadFont();
}

ImGuiSession::~ImGuiSession() {
    ImGui::DestroyContext();
}

bool ImGuiSession::IsInteracting() const {
    return ImGui::IsAnyItemActive() || IsTyping();
}

bool ImGuiSession::IsTyping() const {
    return ImGui::GetIO().WantTextInput;
}

ImGuiRenderer::ImGuiRenderer(bool graphicsReady) : ready_(graphicsReady && ImGui_ImplOpenGL3_Init("#version 130")) {}

ImGuiRenderer::~ImGuiRenderer() {
    if (ready_) {
        ImGui_ImplOpenGL3_Shutdown();
    }
}

void ImGuiRenderer::BeginFrame(SIZE size, float scale, const Design& design) {
    const auto now = std::chrono::steady_clock::now();
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(static_cast<float>(size.cx), static_cast<float>(size.cy));
    io.DeltaTime = std::max(0.0001f, std::chrono::duration<float>(now - lastFrame_).count());
    lastFrame_ = now;

    ApplyStyle(design, scale);
    ImGui_ImplOpenGL3_NewFrame();
    ImGui::NewFrame();
}

void ImGuiRenderer::EndFrame() {
    SkipModalFade();
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

}