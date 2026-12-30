#include "macros/typing_guard.hpp"

namespace etu {

void TypingGuard::Update(bool typing, Hotkeys& hotkeys) {
    const bool closed = typing_ && !typing;
    for (Hotkey key = 1; key < stillHeld_.size(); ++key) {
        if (closed || stillHeld_[key]) {
            stillHeld_[key] = hotkeys.IsPressed(key);
        }
    }
    typing_ = typing;
}

bool TypingGuard::Blocks(Hotkey hotkey) const {
    return IsTypingKey(hotkey) && (typing_ || stillHeld_[MainKey(hotkey) & 0xFF]);
}

}