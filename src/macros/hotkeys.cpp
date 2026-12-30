#include "macros/hotkeys.hpp"

#include "platform/input.hpp"

namespace etu {

void Hotkeys::BeginTick(std::optional<Hotkey> wheel) {
    states_.fill(KeyState::Unknown);
    wheel_ = wheel.value_or(keys::kNone);
}

bool Hotkeys::IsPressed(Hotkey hotkey) {
    const Hotkey key = MainKey(hotkey);
    return key != keys::kNone && ModifiersPressed(hotkey) && IsMainKeyDown(key);
}

bool Hotkeys::ModifiersPressed(Hotkey hotkey) {
    const auto satisfied = [&](Hotkey bit, Hotkey key) { return (hotkey & bit) == 0 || IsMainKeyDown(key); };
    return satisfied(keys::kWin, VK_LWIN) && satisfied(keys::kCtrl, VK_CONTROL) && satisfied(keys::kAlt, VK_MENU) &&
        satisfied(keys::kShift, VK_SHIFT);
}

bool Hotkeys::AnyPressed() {
    for (Hotkey key = 1; key < states_.size(); ++key) {
        if (IsDown(key)) {
            return true;
        }
    }
    return false;
}

bool Hotkeys::IsDown(Hotkey key) {
    if (key >= states_.size()) {
        return false;
    }
    KeyState& state = states_[key];
    if (state == KeyState::Unknown) {
        state = input::IsDown(key) ? KeyState::Down : KeyState::Up;
    }
    return state == KeyState::Down;
}

bool Hotkeys::IsAnyDown(std::initializer_list<Hotkey> candidates) {
    return std::ranges::any_of(candidates, [this](Hotkey key) { return IsDown(key); });
}

bool Hotkeys::IsMainKeyDown(Hotkey key) {
    switch (key) {
    case keys::kNone: return false;
    case keys::kWheelUp:
    case keys::kWheelDown: return key == wheel_;
    case VK_SHIFT: return IsAnyDown({VK_SHIFT, VK_LSHIFT, VK_RSHIFT});
    case VK_CONTROL: return IsAnyDown({VK_CONTROL, VK_LCONTROL, VK_RCONTROL});
    case VK_MENU: return IsAnyDown({VK_MENU, VK_LMENU, VK_RMENU});
    case VK_LWIN: return IsAnyDown({VK_LWIN, VK_RWIN});
    default: return IsDown(key);
    }
}

bool Edge::Rising(bool pressed) {
    const bool before = std::exchange(last_, pressed);
    return pressed && !before;
}

void Edge::Reset() {
    last_ = false;
}

}