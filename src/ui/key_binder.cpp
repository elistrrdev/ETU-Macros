#include "ui/key_binder.hpp"

#include "platform/input.hpp"
#include "ui/widgets.hpp"

namespace etu::ui {

namespace {

bool AnyKeyDown() {
    for (Hotkey key = 1; key < 256; ++key) {
        if (input::IsDown(key)) {
            return true;
        }
    }
    return false;
}

Hotkey HeldModifiers() {
    Hotkey modifiers = keys::kNone;
    if (input::IsDown(VK_LWIN) || input::IsDown(VK_RWIN)) {
        modifiers |= keys::kWin;
    }
    if (input::IsDown(VK_CONTROL)) {
        modifiers |= keys::kCtrl;
    }
    if (input::IsDown(VK_MENU)) {
        modifiers |= keys::kAlt;
    }
    if (input::IsDown(VK_SHIFT)) {
        modifiers |= keys::kShift;
    }
    return modifiers;
}

void ReadOnlyField(const char* id, std::string text, float width) {
    ImGui::SetNextItemWidth(Px(width));
    ImGui::InputText(id, text.data(), text.size() + 1, ImGuiInputTextFlags_ReadOnly);
}

}

bool KeyBinder::Draw(const char* id, Hotkey& key, Hotkey defaultKey) {
    ImGui::PushID(id);
    const ImGuiID self = ImGui::GetID("bind");
    bool changed = false;
    if (stage_ != Stage::Idle && target_ == self) {
        drawn_ = true;
        if (const auto bound = Listen()) {
            key = *bound;
            changed = true;
            ignoreClick_ = IsMouseButton(key);
            Finish();
        }
    }

    const bool active = stage_ != Stage::Idle && target_ == self;
    ReadOnlyField("##name", active ? Preview() : HotkeyName(key), 180.0f);
    if (!active) {
        if (!ignoreClick_ && ResetRequested()) {
            key = defaultKey;
            changed = true;
        }
        Tooltip(("Default: " + HotkeyName(defaultKey) + "\nRight click to reset").c_str());
    }
    ImGui::SameLine();
    const char* label = !active ? "Change" : stage_ == Stage::Listen ? "Press a key..." : "Let go to save...";
    if (ImGui::Button(label) && !active && !ignoreClick_) {
        Start(self);
    }
    ImGui::PopID();
    return changed;
}

void KeyBinder::EndFrame() {
    if (stage_ != Stage::Idle && !drawn_) {
        Finish();
    }
    drawn_ = false;
    if (ImGui::IsAnyMouseDown() || input::IsDown(VK_LBUTTON) || input::IsDown(VK_RBUTTON)) {
        return;
    }
    if (!ImGui::IsMouseReleased(ImGuiMouseButton_Left) && !ImGui::IsMouseReleased(ImGuiMouseButton_Right)) {
        ignoreClick_ = false;
    }
}

void KeyBinder::Start(ImGuiID target) {
    shared_.bindingKey.store(true, std::memory_order_release);
    target_ = target;
    stage_ = Stage::WaitForRelease;
    drawn_ = true;
}

void KeyBinder::Finish() {
    stage_ = Stage::Idle;
    target_ = 0;
    shared_.waitForRelease.store(true, std::memory_order_release);
    shared_.bindingKey.store(false, std::memory_order_release);
}

std::optional<Hotkey> KeyBinder::Listen() {
    if (stage_ == Stage::WaitForRelease) {
        if (AnyKeyDown()) {
            return std::nullopt;
        }
        stage_ = Stage::Listen;
        pressed_.fill(false);
        pendingModifier_ = keys::kNone;
        pendingModifiers_ = keys::kNone;
        hooks_.TakeWheel();
        return std::nullopt;
    }

    const Hotkey modifiers = HeldModifiers();
    if (const auto wheel = hooks_.TakeWheel()) {
        return NormalizeHotkey(*wheel | modifiers);
    }
    if (const auto key = NewKey(modifiers)) {
        return key;
    }
    if (pendingModifier_ != keys::kNone && modifiers == keys::kNone && !input::IsDown(pendingModifier_)) {
        return NormalizeHotkey(pendingModifier_ | pendingModifiers_);
    }
    return std::nullopt;
}

std::optional<Hotkey> KeyBinder::NewKey(Hotkey modifiers) {
    for (Hotkey key = 1; key < pressed_.size(); ++key) {
        const bool down = input::IsDown(key);
        const bool fresh = down && !pressed_[key];
        pressed_[key] = down;
        if (!fresh) {
            continue;
        }
        if (!IsModifierKey(key)) {
            return NormalizeHotkey(key | modifiers);
        }
        pendingModifier_ = key;
        pendingModifiers_ = modifiers;
    }
    return std::nullopt;
}

std::string KeyBinder::Preview() const {
    if (stage_ == Stage::WaitForRelease) {
        return "...";
    }
    const Hotkey modifiers = HeldModifiers();
    return modifiers == keys::kNone ? "..." : ModifierPrefix(modifiers) + "...";
}

}