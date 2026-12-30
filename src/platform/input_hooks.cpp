#include "platform/input_hooks.hpp"

namespace etu {

namespace {

constexpr DWORD kInjectedKey = LLKHF_INJECTED | LLKHF_LOWER_IL_INJECTED;
constexpr DWORD kInjectedMouse = LLMHF_INJECTED | LLMHF_LOWER_IL_INJECTED;

class ScopedHook {
public:
    ScopedHook(int type, HOOKPROC callback)
        : hook_(SetWindowsHookExW(type, callback, GetModuleHandleW(nullptr), 0)) {}

    ~ScopedHook() {
        if (hook_) {
            UnhookWindowsHookEx(hook_);
        }
    }

    ScopedHook(const ScopedHook&) = delete;
    ScopedHook& operator=(const ScopedHook&) = delete;

private:
    HHOOK hook_;
};

}

InputHooks::InputHooks() : thread_([this](std::stop_token stop) { Run(stop); }) {}

InputHooks::~InputHooks() {
    thread_.request_stop();
    thread_.join();
}

void InputHooks::Run(std::stop_token stop) {
    MSG message{};
    PeekMessageW(&message, nullptr, WM_USER, WM_USER, PM_NOREMOVE);
    const std::stop_callback quit(stop, [thread = GetCurrentThreadId()] { PostThreadMessageW(thread, WM_QUIT, 0, 0); });
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);

    active_.store(this, std::memory_order_release);
    {
        const ScopedHook keyboard(WH_KEYBOARD_LL, KeyboardCallback);
        const ScopedHook mouse(WH_MOUSE_LL, MouseCallback);
        while (GetMessageW(&message, nullptr, 0, 0) > 0) {
            DispatchMessageW(&message);
        }
    }
    active_.store(nullptr, std::memory_order_release);
}

LRESULT CALLBACK InputHooks::KeyboardCallback(int code, WPARAM message, LPARAM data) {
    InputHooks* const hooks = active_.load(std::memory_order_acquire);
    if (code == HC_ACTION && hooks) {
        const auto& event = *reinterpret_cast<const KBDLLHOOKSTRUCT*>(data);
        if ((event.flags & kInjectedKey) == 0) {
            hooks->OnKey(event.vkCode, message == WM_KEYDOWN || message == WM_SYSKEYDOWN);
        }
    }
    return CallNextHookEx(nullptr, code, message, data);
}

LRESULT CALLBACK InputHooks::MouseCallback(int code, WPARAM message, LPARAM data) {
    InputHooks* const hooks = active_.load(std::memory_order_acquire);
    if (code == HC_ACTION && hooks && message == WM_MOUSEWHEEL) {
        const auto& event = *reinterpret_cast<const MSLLHOOKSTRUCT*>(data);
        if ((event.flags & kInjectedMouse) == 0) {
            hooks->OnWheel(static_cast<short>(HIWORD(event.mouseData)));
        }
    }
    return CallNextHookEx(nullptr, code, message, data);
}

void InputHooks::OnKey(Hotkey key, bool down) {
    activity_.fetch_add(1, std::memory_order_acq_rel);
    std::uint32_t current = watched_.load(std::memory_order_acquire);
    const auto isWatched = [&] {
        const Hotkey watched = current & ~kHeldBit;
        return watched == key || watched == NormalizeHotkey(key);
    };
    while (isWatched()) {
        const std::uint32_t changed = down ? current | kHeldBit : current & ~kHeldBit;
        if (watched_.compare_exchange_weak(current, changed, std::memory_order_acq_rel)) {
            break;
        }
    }
}

void InputHooks::OnWheel(int amount) {
    if (amount != 0) {
        wheel_.store(amount > 0 ? keys::kWheelUp : keys::kWheelDown, std::memory_order_release);
    }
}

void InputHooks::WatchKey(Hotkey key) {
    if ((watched_.load(std::memory_order_acquire) & ~kHeldBit) != key) {
        watched_.store(key, std::memory_order_release);
    }
}

bool InputHooks::IsWatchedKeyHeld() const {
    return (watched_.load(std::memory_order_acquire) & kHeldBit) != 0;
}

std::uint64_t InputHooks::KeyboardActivity() const {
    return activity_.load(std::memory_order_acquire);
}

std::optional<Hotkey> InputHooks::TakeWheel() {
    const Hotkey wheel = wheel_.exchange(keys::kNone, std::memory_order_acq_rel);
    return wheel == keys::kNone ? std::nullopt : std::optional<Hotkey>(wheel);
}

}