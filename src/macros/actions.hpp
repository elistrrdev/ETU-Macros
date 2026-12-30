#pragma once

#include "core/settings.hpp"

namespace etu::actions {

Hotkey SlotKey(int slot);
void OpenChat(const GlobalSettings& global);
void SendChat(const GlobalSettings& global, const std::string& text, Hotkey sendKey);
void HoldShiftLock(const GlobalSettings& global);
void ReleaseShiftLock(const GlobalSettings& global);
void Spin(int pixels, int fps);
void Wallhop(const WallhopSettings& wallhop);

}