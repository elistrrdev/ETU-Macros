#pragma once

#include "core/shared_state.hpp"
#include "macros/catalog.hpp"
#include "platform/text_field_watch.hpp"

namespace etu {

class MacroEngine {
public:
    MacroEngine(SharedState& state, InputHooks& hooks, LagSwitch& lagSwitch);
    ~MacroEngine();
    MacroEngine(const MacroEngine&) = delete;
    MacroEngine& operator=(const MacroEngine&) = delete;

private:
    void Run(std::stop_token stop);
    bool Tick();
    bool IsBinding();
    void UpdateTyping(const GlobalSettings& global);
    void PauseAll();

    SharedState& state_;
    InputHooks& hooks_;
    TextFieldWatch textField_;
    Hotkeys hotkeys_;
    TypingGuard typing_;
    Roblox roblox_;
    std::atomic<bool> spinning_{false};
    WorkerPool workers_;
    MacroPtr antiAfk_;
    std::vector<MacroPtr> macros_;
    std::jthread thread_;
};

}