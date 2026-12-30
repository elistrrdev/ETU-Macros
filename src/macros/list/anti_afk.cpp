#include "macros/catalog.hpp"

#include "platform/input.hpp"
#include "platform/process.hpp"
#include "platform/timing.hpp"

namespace etu {

namespace {

using Clock = std::chrono::steady_clock;

constexpr int kTapMs = 20;
constexpr int kBetweenTapsMs = 20;
constexpr int kClickMs = 50;
constexpr int kAfterClickMs = 100;
constexpr int kBeforePressMs = 500;
constexpr int kAfterPressMs = 200;
constexpr int kBeforeReturnMs = 50;

void PressKey(const AntiAfkSettings& settings) {
    input::Tap(settings.key, kTapMs);
    if (settings.doublePress) {
        Wait(kBetweenTapsMs);
        input::Tap(settings.key, kTapMs);
    }
}

void Raise(HWND window) {
    for (const HWND position : {HWND_TOPMOST, HWND_NOTOPMOST}) {
        SetWindowPos(window, position, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
    }
}

void ClickCenter(HWND window) {
    RECT area{};
    if (!GetWindowRect(window, &area)) {
        return;
    }
    POINT before{};
    const bool known = GetCursorPos(&before) != FALSE;
    SetCursorPos(area.left + (area.right - area.left) / 2, area.top + (area.bottom - area.top) / 2);
    input::Tap(VK_LBUTTON, kClickMs);
    if (known) {
        Wait(kAfterClickMs);
        SetCursorPos(before.x, before.y);
    }
}

void PressInBackground(HWND roblox, const AntiAfkSettings& settings) {
    const HWND before = GetForegroundWindow();
    if (IsIconic(roblox)) {
        ShowWindowAsync(roblox, SW_RESTORE);
    }
    Raise(roblox);
    ClickCenter(roblox);
    Wait(kBeforePressMs);
    PressKey(settings);
    Wait(kAfterPressMs);
    if (before) {
        Raise(before);
        Wait(kBeforeReturnMs);
        SetForegroundWindow(before);
    }
}

bool IsInForeground(const Roblox::Processes& targets) {
    return std::ranges::find(targets, process::ForegroundId()) != targets.end();
}

class AntiAfk final : public Macro {
public:
    void Tick(MacroContext& context) override {
        const AntiAfkSettings& settings = context.settings->antiAfk;
        const Roblox::Processes& targets = context.roblox.Targets();
        if (!settings.enabled || targets.empty()) {
            lastInput_.reset();
            return;
        }
        const bool foreground = IsInForeground(targets);
        NoticeInput(context.hooks, foreground);
        if (Clock::now() - *lastInput_ >= std::chrono::minutes(std::max(settings.minutes, 1))) {
            Press(settings, targets, foreground);
            lastInput_ = Clock::now();
        }
    }

private:
    void NoticeInput(const InputHooks& hooks, bool foreground) {
        if (!lastInput_) {
            lastInput_ = Clock::now();
        }
        const std::uint64_t activity = hooks.KeyboardActivity();
        if (foreground && activity != seenActivity_) {
            seenActivity_ = activity;
            lastInput_ = Clock::now();
        }
    }

    static void Press(const AntiAfkSettings& settings, const Roblox::Processes& targets, bool foreground) {
        if (MainKey(settings.key) == keys::kNone) {
            return;
        }
        if (foreground) {
            PressKey(settings);
        } else if (const HWND window = process::NewestWindow(targets)) {
            PressInBackground(window, settings);
        }
    }

    std::optional<Clock::time_point> lastInput_;
    std::uint64_t seenActivity_ = 0;
};

}

MacroPtr MakeAntiAfk() {
    return std::make_unique<AntiAfk>();
}

}