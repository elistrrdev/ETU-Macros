#pragma once

#include "core/hotkey.hpp"

namespace etu {

class InputHooks {
public:
    InputHooks();
    ~InputHooks();
    InputHooks(const InputHooks&) = delete;
    InputHooks& operator=(const InputHooks&) = delete;

    void WatchKey(Hotkey key);
    bool IsWatchedKeyHeld() const;
    std::uint64_t KeyboardActivity() const;
    std::optional<Hotkey> TakeWheel();

private:
    static LRESULT CALLBACK KeyboardCallback(int code, WPARAM message, LPARAM data);
    static LRESULT CALLBACK MouseCallback(int code, WPARAM message, LPARAM data);

    void Run(std::stop_token stop);
    void OnKey(Hotkey key, bool down);
    void OnWheel(int amount);

    static constexpr std::uint32_t kHeldBit = 0x80000000;

    static inline std::atomic<InputHooks*> active_{nullptr};

    std::atomic<std::uint32_t> watched_{keys::kNone};
    std::atomic<std::uint64_t> activity_{0};
    std::atomic<Hotkey> wheel_{keys::kNone};
    std::jthread thread_;
};

}