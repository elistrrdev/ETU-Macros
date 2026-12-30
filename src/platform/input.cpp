#include "platform/input.hpp"

#include "core/text.hpp"
#include "platform/timing.hpp"

namespace etu::input {

namespace {

constexpr int kWheelNotches = 100;
constexpr WORD kShiftState = 1;
constexpr WORD kCtrlState = 2;
constexpr WORD kAltState = 4;
constexpr std::size_t kMostEvents = 9;

struct Modifier {
    Hotkey bit;
    Hotkey key;
};

constexpr std::array<Modifier, 4> kModifiers{{
    {keys::kWin, VK_LWIN},
    {keys::kCtrl, VK_CONTROL},
    {keys::kAlt, VK_MENU},
    {keys::kShift, VK_SHIFT},
}};

std::atomic<int> displayScale{100};

HKL CurrentLayout() {
    const HWND window = GetForegroundWindow();
    return GetKeyboardLayout(window ? GetWindowThreadProcessId(window, nullptr) : 0);
}

bool IsExtended(Hotkey key) {
    switch (key) {
    case VK_RCONTROL:
    case VK_RMENU:
    case VK_LWIN:
    case VK_RWIN:
    case VK_APPS:
    case VK_INSERT:
    case VK_DELETE:
    case VK_HOME:
    case VK_END:
    case VK_PRIOR:
    case VK_NEXT:
    case VK_LEFT:
    case VK_UP:
    case VK_RIGHT:
    case VK_DOWN:
    case VK_NUMLOCK:
    case VK_DIVIDE: return true;
    default: return false;
    }
}

WORD ScanCode(Hotkey key, HKL layout) {
    switch (key) {
    case VK_SHIFT:
    case VK_LSHIFT: return 0x2A;
    case VK_RSHIFT: return 0x36;
    case VK_CONTROL:
    case VK_LCONTROL:
    case VK_RCONTROL: return 0x1D;
    case VK_MENU:
    case VK_LMENU:
    case VK_RMENU: return 0x38;
    default: return static_cast<WORD>(MapVirtualKeyExW(key, MAPVK_VK_TO_VSC, layout) & 0xFF);
    }
}

INPUT KeyboardEvent(WORD code, DWORD flags) {
    INPUT event{};
    event.type = INPUT_KEYBOARD;
    event.ki.wScan = code;
    event.ki.dwFlags = flags;
    event.ki.dwExtraInfo = kInjectedTag;
    return event;
}

INPUT MouseEvent(DWORD flags, int data = 0) {
    INPUT event{};
    event.type = INPUT_MOUSE;
    event.mi.mouseData = static_cast<DWORD>(data);
    event.mi.dwFlags = flags;
    event.mi.dwExtraInfo = kInjectedTag;
    return event;
}

INPUT ButtonEvent(Hotkey button, bool down) {
    switch (button) {
    case VK_LBUTTON: return MouseEvent(down ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_LEFTUP);
    case VK_RBUTTON: return MouseEvent(down ? MOUSEEVENTF_RIGHTDOWN : MOUSEEVENTF_RIGHTUP);
    case VK_MBUTTON: return MouseEvent(down ? MOUSEEVENTF_MIDDLEDOWN : MOUSEEVENTF_MIDDLEUP);
    default: return MouseEvent(down ? MOUSEEVENTF_XDOWN : MOUSEEVENTF_XUP, button == VK_XBUTTON1 ? XBUTTON1 : XBUTTON2);
    }
}

INPUT WheelEvent(Hotkey wheel) {
    constexpr int kAmount = kWheelNotches * WHEEL_DELTA;
    return MouseEvent(MOUSEEVENTF_WHEEL, wheel == keys::kWheelUp ? kAmount : -kAmount);
}

class Batch {
public:
    void Add(const INPUT& event) { events_[count_++] = event; }

    void AddMainKey(Hotkey key, bool down) {
        if (IsMouseButton(key)) {
            Add(ButtonEvent(key, down));
        } else {
            AddKey(key, down);
        }
    }

    void PressModifiers(Hotkey hotkey) {
        for (const Modifier& modifier : kModifiers) {
            if ((hotkey & modifier.bit) != 0) {
                AddKey(modifier.key, true);
            }
        }
    }

    void ReleaseModifiers(Hotkey hotkey) {
        for (auto modifier = kModifiers.rbegin(); modifier != kModifiers.rend(); ++modifier) {
            if ((hotkey & modifier->bit) != 0) {
                AddKey(modifier->key, false);
            }
        }
    }

    void Send() {
        if (count_ > 0) {
            SendInput(static_cast<UINT>(count_), events_.data(), sizeof(INPUT));
        }
    }

private:
    void AddKey(Hotkey key, bool down) {
        const WORD code = ScanCode(key, layout_);
        if (code != 0) {
            const DWORD extended = IsExtended(key) ? KEYEVENTF_EXTENDEDKEY : 0;
            Add(KeyboardEvent(code, KEYEVENTF_SCANCODE | extended | (down ? 0 : KEYEVENTF_KEYUP)));
        }
    }

    HKL layout_ = CurrentLayout();
    std::array<INPUT, kMostEvents> events_{};
    std::size_t count_ = 0;
};

void SendSingle(INPUT event) {
    SendInput(1, &event, sizeof(event));
}

void TypeUnicode(wchar_t character, int delayMs) {
    SendSingle(KeyboardEvent(character, KEYEVENTF_UNICODE));
    SendSingle(KeyboardEvent(character, KEYEVENTF_UNICODE | KEYEVENTF_KEYUP));
    Wait(delayMs);
}

std::optional<Hotkey> HotkeyFor(wchar_t character) {
    const auto found = static_cast<WORD>(VkKeyScanExW(character, CurrentLayout()));
    const WORD state = HIBYTE(found);
    if ((state & ~(kShiftState | kCtrlState | kAltState)) != 0) {
        return std::nullopt;
    }
    Hotkey hotkey = LOBYTE(found);
    hotkey |= (state & kShiftState) != 0 ? keys::kShift : 0;
    hotkey |= (state & kCtrlState) != 0 ? keys::kCtrl : 0;
    hotkey |= (state & kAltState) != 0 ? keys::kAlt : 0;
    return hotkey;
}

void TypeWithKeys(wchar_t character, int milliseconds) {
    if (const auto hotkey = HotkeyFor(character)) {
        Tap(*hotkey, milliseconds);
    } else {
        TypeUnicode(character, milliseconds);
    }
}

LONG Scaled(int distance) {
    return static_cast<LONG>(static_cast<std::int64_t>(distance) * displayScale.load(std::memory_order_relaxed) / 100);
}

}

void SetDisplayScale(int percent) {
    displayScale.store(percent, std::memory_order_relaxed);
}

bool IsDown(Hotkey key) {
    return key >= 1 && key <= 255 && (GetAsyncKeyState(static_cast<int>(key)) & 0x8000) != 0;
}

void Hold(Hotkey hotkey) {
    const Hotkey key = MainKey(hotkey);
    if (key == keys::kNone) {
        return;
    }
    Batch batch;
    batch.PressModifiers(hotkey);
    if (IsWheel(key)) {
        batch.Add(WheelEvent(key));
        batch.ReleaseModifiers(hotkey);
    } else {
        batch.AddMainKey(key, true);
    }
    batch.Send();
}

void Release(Hotkey hotkey) {
    const Hotkey key = MainKey(hotkey);
    if (key == keys::kNone || IsWheel(key)) {
        return;
    }
    Batch batch;
    batch.AddMainKey(key, false);
    batch.ReleaseModifiers(hotkey);
    batch.Send();
}

void Tap(Hotkey hotkey, int milliseconds) {
    Hold(hotkey);
    Wait(milliseconds);
    Release(hotkey);
}

void MoveMouse(int dx, int dy) {
    INPUT event = MouseEvent(MOUSEEVENTF_MOVE);
    event.mi.dx = Scaled(dx);
    event.mi.dy = Scaled(dy);
    SendSingle(event);
}

void PressCharacter(char character, int milliseconds) {
    TypeWithKeys(static_cast<unsigned char>(character), milliseconds);
}

void TypeText(const std::string& text, int delayMs, bool unicode) {
    for (const wchar_t character : Widen(text)) {
        if (unicode) {
            TypeUnicode(character, delayMs);
        } else {
            TypeWithKeys(character, delayMs);
        }
    }
}

}