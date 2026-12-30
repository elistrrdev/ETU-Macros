#pragma once

#include "core/shared_state.hpp"
#include "platform/input_hooks.hpp"

#include <imgui.h>

namespace etu::ui {

class KeyBinder {
public:
    KeyBinder(SharedState& shared, InputHooks& hooks) : shared_(shared), hooks_(hooks) {}

    bool Draw(const char* id, Hotkey& key, Hotkey defaultKey);
    void EndFrame();

private:
    enum class Stage { Idle, WaitForRelease, Listen };

    void Start(ImGuiID target);
    void Finish();
    std::optional<Hotkey> Listen();
    std::optional<Hotkey> NewKey(Hotkey modifiers);
    std::string Preview() const;

    SharedState& shared_;
    InputHooks& hooks_;
    Stage stage_ = Stage::Idle;
    ImGuiID target_ = 0;
    bool drawn_ = false;
    bool ignoreClick_ = false;
    std::array<bool, 256> pressed_{};
    Hotkey pendingModifier_ = keys::kNone;
    Hotkey pendingModifiers_ = keys::kNone;
};

}