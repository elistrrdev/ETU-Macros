#pragma once

#include "core/settings.hpp"
#include "macros/hotkeys.hpp"
#include "macros/roblox.hpp"
#include "macros/typing_guard.hpp"
#include "macros/worker_pool.hpp"
#include "platform/input_hooks.hpp"

namespace etu {

using SettingsPtr = std::shared_ptr<const Settings>;

struct MacroContext {
    SettingsPtr settings;
    Hotkeys& hotkeys;
    Roblox& roblox;
    WorkerPool& workers;
    InputHooks& hooks;
    std::atomic<bool>& spinning;
    TypingGuard& typing;

    bool IsKeyPressed(Hotkey key) {
        return !typing.Blocks(key) && hotkeys.IsPressed(key);
    }

    bool IsPressed(const Trigger& trigger) {
        return trigger.enabled && roblox.Allows(settings->global) && IsKeyPressed(trigger.key);
    }
};

class Macro {
public:
    virtual ~Macro() = default;
    virtual void Tick(MacroContext& context) = 0;
    virtual void Pause() {}
};

}