#include "core/hotkey.hpp"

#include "core/text.hpp"

namespace etu {

namespace {

struct ModifierName {
    Hotkey bit;
    const char* prefix;
};

struct KeyName {
    Hotkey key;
    const char* name;
};

constexpr std::array<ModifierName, 4> kModifierNames{{
    {keys::kWin, "Win + "},
    {keys::kCtrl, "Ctrl + "},
    {keys::kAlt, "Alt + "},
    {keys::kShift, "Shift + "},
}};

constexpr KeyName kKeyNames[]{
    {keys::kNone, "None"},
    {keys::kWheelUp, "Mouse Wheel Up"},
    {keys::kWheelDown, "Mouse Wheel Down"},
    {VK_LBUTTON, "Mouse Left"},
    {VK_RBUTTON, "Mouse Right"},
    {VK_MBUTTON, "Mouse Middle"},
    {VK_XBUTTON1, "Mouse X1"},
    {VK_XBUTTON2, "Mouse X2"},
    {VK_BACK, "Backspace"},
    {VK_TAB, "Tab"},
    {VK_RETURN, "Enter"},
    {VK_SHIFT, "Shift"},
    {VK_CONTROL, "Ctrl"},
    {VK_MENU, "Alt"},
    {VK_PAUSE, "Pause"},
    {VK_CAPITAL, "Caps Lock"},
    {VK_ESCAPE, "Escape"},
    {VK_SPACE, "Space"},
    {VK_PRIOR, "Page Up"},
    {VK_NEXT, "Page Down"},
    {VK_END, "End"},
    {VK_HOME, "Home"},
    {VK_LEFT, "Left"},
    {VK_UP, "Up"},
    {VK_RIGHT, "Right"},
    {VK_DOWN, "Down"},
    {VK_SNAPSHOT, "Print Screen"},
    {VK_INSERT, "Insert"},
    {VK_DELETE, "Delete"},
    {VK_LWIN, "Left Windows"},
    {VK_RWIN, "Right Windows"},
    {VK_APPS, "Menu"},
    {VK_NUMLOCK, "Num Lock"},
    {VK_SCROLL, "Scroll Lock"},
    {VK_MULTIPLY, "Numpad *"},
    {VK_ADD, "Numpad +"},
    {VK_SUBTRACT, "Numpad -"},
    {VK_DECIMAL, "Numpad ."},
    {VK_DIVIDE, "Numpad /"},
    {VK_LSHIFT, "Left Shift"},
    {VK_RSHIFT, "Right Shift"},
    {VK_LCONTROL, "Left Ctrl"},
    {VK_RCONTROL, "Right Ctrl"},
    {VK_LMENU, "Left Alt"},
    {VK_RMENU, "Right Alt"},
};

bool IsFunctionKey(Hotkey key) {
    return key >= VK_F1 && key <= VK_F24;
}

bool IsNumpadDigit(Hotkey key) {
    return key >= VK_NUMPAD0 && key <= VK_NUMPAD9;
}

Hotkey WithoutSide(Hotkey key) {
    switch (key) {
    case VK_LSHIFT:
    case VK_RSHIFT: return VK_SHIFT;
    case VK_LCONTROL:
    case VK_RCONTROL: return VK_CONTROL;
    case VK_LMENU:
    case VK_RMENU: return VK_MENU;
    default: return key;
    }
}

Hotkey ModifierBitOf(Hotkey key) {
    switch (key) {
    case VK_SHIFT: return keys::kShift;
    case VK_CONTROL: return keys::kCtrl;
    case VK_MENU: return keys::kAlt;
    case VK_LWIN:
    case VK_RWIN: return keys::kWin;
    default: return 0;
    }
}

std::string CharacterOf(Hotkey key) {
    const auto character = static_cast<wchar_t>(MapVirtualKeyW(key, MAPVK_VK_TO_CHAR) & 0xFFFF);
    return character > L' ' ? Narrow(std::wstring_view(&character, 1)) : std::string();
}

std::string HexOf(Hotkey key) {
    std::array<char, 16> buffer{};
    std::snprintf(buffer.data(), buffer.size(), "0x%X", key);
    return buffer.data();
}

std::string MainKeyName(Hotkey key) {
    const auto known = std::ranges::find(kKeyNames, key, &KeyName::key);
    if (known != std::end(kKeyNames)) {
        return known->name;
    }
    if (IsFunctionKey(key)) {
        return "F" + std::to_string(key - VK_F1 + 1);
    }
    if (IsNumpadDigit(key)) {
        return "Numpad " + std::to_string(key - VK_NUMPAD0);
    }
    const std::string character = CharacterOf(key);
    return character.empty() ? HexOf(key) : character;
}

}

bool IsModifierKey(Hotkey key) {
    return ModifierBitOf(WithoutSide(MainKey(key))) != 0;
}

bool IsTypingKey(Hotkey hotkey) {
    if ((hotkey & (keys::kCtrl | keys::kAlt | keys::kWin)) != 0) {
        return false;
    }
    return !IsFunctionKey(MainKey(hotkey)) && !IsMouseButton(hotkey) && !IsWheel(hotkey);
}

Hotkey NormalizeHotkey(Hotkey hotkey) {
    const Hotkey key = WithoutSide(MainKey(hotkey));
    return ((hotkey & ~keys::kKeyMask) & ~ModifierBitOf(key)) | key;
}

std::string ModifierPrefix(Hotkey hotkey) {
    std::string prefix;
    for (const ModifierName& modifier : kModifierNames) {
        if ((hotkey & modifier.bit) != 0) {
            prefix += modifier.prefix;
        }
    }
    return prefix;
}

std::string HotkeyName(Hotkey hotkey) {
    return ModifierPrefix(hotkey) + MainKeyName(MainKey(hotkey));
}

}