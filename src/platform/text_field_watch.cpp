#include "platform/text_field_watch.hpp"

#include <imm.h>

namespace etu {

using namespace std::chrono_literals;

namespace {

constexpr WPARAM kGetOpenStatus = 0x0005;
constexpr UINT kAnswerTimeoutMs = 50;
constexpr auto kWatchInterval = 10ms;
constexpr auto kIdleInterval = 50ms;

}

std::optional<bool> IsTextInputOpen(HWND window) {
    const HWND ime = window ? ImmGetDefaultIMEWnd(window) : nullptr;
    DWORD_PTR open = 0;
    if (!ime || !SendMessageTimeoutW(ime, WM_IME_CONTROL, kGetOpenStatus, 0, SMTO_ABORTIFHUNG, kAnswerTimeoutMs, &open)) {
        return std::nullopt;
    }
    return open != 0;
}

TextFieldWatch::TextFieldWatch() : thread_([this](std::stop_token stop) { Run(stop); }) {}

void TextFieldWatch::Run(std::stop_token stop) {
    while (!stop.stop_requested()) {
        const bool enabled = enabled_.load(std::memory_order_acquire);
        if (!enabled) {
            active_.store(false, std::memory_order_release);
        } else if (const auto open = IsTextInputOpen(GetForegroundWindow())) {
            active_.store(*open, std::memory_order_release);
        }
        std::this_thread::sleep_for(enabled ? kWatchInterval : kIdleInterval);
    }
}

}