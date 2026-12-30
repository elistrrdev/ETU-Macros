#pragma once

#include "core/hotkey.hpp"

namespace etu {

class Hotkeys {
public:
    void BeginTick(std::optional<Hotkey> wheel);
    bool IsPressed(Hotkey hotkey);
    bool ModifiersPressed(Hotkey hotkey);
    bool AnyPressed();

private:
    enum class KeyState : std::uint8_t { Unknown, Up, Down };

    bool IsDown(Hotkey key);
    bool IsAnyDown(std::initializer_list<Hotkey> candidates);
    bool IsMainKeyDown(Hotkey key);

    std::array<KeyState, 256> states_{};
    Hotkey wheel_ = keys::kNone;
};

class Edge {
public:
    bool Rising(bool pressed);
    void Reset();

private:
    bool last_ = false;
};

}