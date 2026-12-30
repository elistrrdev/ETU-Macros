#pragma once

#include "ui/pages/pages.hpp"

namespace etu::ui::pages {

inline constexpr const char* kHoldLabel = "Only while the key is held";

inline void KeyRow(UiContext& context, const char* label, const char* id, Hotkey& key, Hotkey defaultKey) {
    RowLabel(label);
    context.keyBinder.Draw(id, key, defaultKey);
}

inline void HowToUse(std::initializer_list<const char*> paragraphs) {
    Section("How to use");
    for (const char* paragraph : paragraphs) {
        Paragraph(paragraph);
    }
}

}