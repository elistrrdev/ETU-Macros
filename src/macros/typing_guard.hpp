#pragma once

#include "macros/hotkeys.hpp"

namespace etu {

class TypingGuard {
public:
    void Update(bool typing, Hotkeys& hotkeys);
    bool Blocks(Hotkey hotkey) const;

private:
    bool typing_ = false;
    std::array<bool, 256> stillHeld_{};
};

}