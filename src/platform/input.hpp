#pragma once

#include "core/hotkey.hpp"

namespace etu::input {

inline constexpr ULONG_PTR kInjectedTag = 0x45545531;

void SetDisplayScale(int percent);
bool IsDown(Hotkey key);
void Hold(Hotkey hotkey);
void Release(Hotkey hotkey);
void Tap(Hotkey hotkey, int milliseconds);
void MoveMouse(int dx, int dy);
void PressCharacter(char character, int milliseconds);
void TypeText(const std::string& text, int delayMs, bool unicode);

}