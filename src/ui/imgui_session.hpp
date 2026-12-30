#pragma once

#include "core/design.hpp"

namespace etu::ui {

class ImGuiSession {
public:
    ImGuiSession();
    ~ImGuiSession();
    ImGuiSession(const ImGuiSession&) = delete;
    ImGuiSession& operator=(const ImGuiSession&) = delete;

    bool IsInteracting() const;
    bool IsTyping() const;
};

class ImGuiRenderer {
public:
    explicit ImGuiRenderer(bool graphicsReady);
    ~ImGuiRenderer();
    ImGuiRenderer(const ImGuiRenderer&) = delete;
    ImGuiRenderer& operator=(const ImGuiRenderer&) = delete;

    bool IsReady() const { return ready_; }
    void BeginFrame(SIZE size, float scale, const Design& design);
    void EndFrame();

private:
    bool ready_ = false;
    std::chrono::steady_clock::time_point lastFrame_ = std::chrono::steady_clock::now();
};

}