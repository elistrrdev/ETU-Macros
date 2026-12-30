#pragma once

namespace etu {

using Hotkey = unsigned int;

namespace keys {

inline constexpr Hotkey kNone = 0;
inline constexpr Hotkey kWheelUp = 256;
inline constexpr Hotkey kWheelDown = 257;
inline constexpr Hotkey kKeyMask = 0xFFFF;
inline constexpr Hotkey kShift = 0x10000;
inline constexpr Hotkey kCtrl = 0x20000;
inline constexpr Hotkey kAlt = 0x40000;
inline constexpr Hotkey kWin = 0x80000;
inline constexpr Hotkey kModifierMask = kShift | kCtrl | kAlt | kWin;

}

constexpr Hotkey MainKey(Hotkey hotkey) {
    return hotkey & keys::kKeyMask;
}

constexpr bool IsWheel(Hotkey hotkey) {
    return MainKey(hotkey) == keys::kWheelUp || MainKey(hotkey) == keys::kWheelDown;
}

constexpr bool IsMouseButton(Hotkey hotkey) {
    const Hotkey key = MainKey(hotkey);
    return key == VK_LBUTTON || key == VK_RBUTTON || key == VK_MBUTTON || key == VK_XBUTTON1 || key == VK_XBUTTON2;
}

bool IsModifierKey(Hotkey key);
bool IsTypingKey(Hotkey hotkey);
Hotkey NormalizeHotkey(Hotkey hotkey);
std::string ModifierPrefix(Hotkey hotkey);
std::string HotkeyName(Hotkey hotkey);

}