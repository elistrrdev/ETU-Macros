#include "macros/engine.hpp"

#include "platform/input.hpp"
#include "platform/timing.hpp"

namespace etu {

namespace {

constexpr int kActiveSleepMs = 2;
constexpr int kPausedSleepMs = 5;

}

MacroEngine::MacroEngine(SharedState& state, InputHooks& hooks, LagSwitch& lagSwitch)
    : state_(state), hooks_(hooks), antiAfk_(MakeAntiAfk()), macros_(MakeAllMacros(lagSwitch, state.adminNeeded)),
      thread_([this](std::stop_token stop) { Run(stop); }) {}

MacroEngine::~MacroEngine() {
    thread_.request_stop();
    thread_.join();
    PauseAll();
    workers_.JoinAll();
}

void MacroEngine::Run(std::stop_token stop) {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);
    while (!stop.stop_requested()) {
        const bool active = Tick();
        if (!active) {
            PauseAll();
        }
        Wait(active ? kActiveSleepMs : kPausedSleepMs);
    }
}

bool MacroEngine::Tick() {
    const bool capturing = state_.bindingKey.load(std::memory_order_acquire);
    hotkeys_.BeginTick(capturing ? std::nullopt : hooks_.TakeWheel());

    MacroContext context{state_.Read(), hotkeys_, roblox_, workers_, hooks_, spinning_, typing_};
    input::SetDisplayScale(context.settings->global.displayScale);
    roblox_.Refresh(*context.settings);
    state_.robloxFound.store(roblox_.IsFound(), std::memory_order_release);
    workers_.Prune();

    if (IsBinding()) {
        return false;
    }
    UpdateTyping(context.settings->global);
    antiAfk_->Tick(context);
    if (!context.settings->global.macrosEnabled) {
        return false;
    }
    for (const MacroPtr& macro : macros_) {
        macro->Tick(context);
    }
    return true;
}

bool MacroEngine::IsBinding() {
    if (state_.bindingKey.load(std::memory_order_acquire)) {
        return true;
    }
    if (!state_.waitForRelease.load(std::memory_order_acquire)) {
        return false;
    }
    if (hotkeys_.AnyPressed()) {
        return true;
    }
    state_.waitForRelease.store(false, std::memory_order_release);
    return false;
}

void MacroEngine::UpdateTyping(const GlobalSettings& global) {
    textField_.Watch(global.pauseWhileTyping && roblox_.IsForeground());
    const bool typing = textField_.IsActive() || state_.typing.load(std::memory_order_acquire);
    typing_.Update(global.pauseWhileTyping && typing, hotkeys_);
}

void MacroEngine::PauseAll() {
    for (const MacroPtr& macro : macros_) {
        macro->Pause();
    }
}

}