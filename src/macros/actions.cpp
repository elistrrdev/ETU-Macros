#include "macros/actions.hpp"

#include "core/camera_math.hpp"
#include "platform/input.hpp"
#include "platform/timing.hpp"

namespace etu::actions {

namespace {

constexpr int kChatKeyMs = 50;
constexpr int kChatOpenMs = 25;
constexpr int kBeforeSendMs = 100;
constexpr int kSendKeyMs = 35;
constexpr int kJumpMs = 100;

}

Hotkey SlotKey(int slot) {
    return static_cast<Hotkey>('0' + std::clamp(slot, 0, 9));
}

void OpenChat(const GlobalSettings& global) {
    if (global.forceSlashChat) {
        input::PressCharacter('/', kChatKeyMs);
    } else {
        input::Tap(global.chatKey, kChatKeyMs);
    }
}

void SendChat(const GlobalSettings& global, const std::string& text, Hotkey sendKey) {
    OpenChat(global);
    Wait(kChatOpenMs);
    input::TypeText(text, global.typingDelayMs, global.unicodeTyping);
    Wait(kBeforeSendMs);
    input::Tap(sendKey, kSendKeyMs);
}

void HoldShiftLock(const GlobalSettings& global) {
    if (global.zoomInsteadOfShift) {
        input::Hold(global.zoomReverse ? keys::kWheelDown : keys::kWheelUp);
    } else {
        input::Hold(global.shiftLockKey);
    }
}

void ReleaseShiftLock(const GlobalSettings& global) {
    if (!global.zoomInsteadOfShift) {
        input::Release(global.shiftLockKey);
    }
}

void Spin(int pixels, int fps) {
    const camera::FrameDelays delays = camera::FrameDelaysFor(fps);
    input::MoveMouse(pixels, 0);
    Wait(delays.first);
    input::MoveMouse(-pixels, 0);
    Wait(delays.second);
}

void Wallhop(const WallhopSettings& wallhop) {
    const int length = std::max(wallhop.lengthMs, 1);
    const int wanted = std::max(wallhop.bonusDelayMs, 0);
    const int bonus = wanted < length ? wanted : 0;
    const int side = wallhop.left ? -wallhop.pixels : wallhop.pixels;

    input::MoveMouse(side, wallhop.vertical);
    if (wallhop.flickBack) {
        Wait(bonus);
    }
    if (wallhop.jump) {
        input::Hold(wallhop.jumpKey);
    }
    if (wallhop.flickBack) {
        Wait(length - bonus);
        input::MoveMouse(-side, -wallhop.vertical);
    }
    if (wallhop.jump) {
        Wait(kJumpMs - length);
        input::Release(wallhop.jumpKey);
    }
}

}