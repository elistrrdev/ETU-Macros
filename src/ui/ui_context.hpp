#pragma once

#include "config/profile_store.hpp"
#include "core/macro_info.hpp"
#include "core/shared_state.hpp"
#include "platform/lag_switch.hpp"
#include "ui/key_binder.hpp"
#include "ui/widgets.hpp"

namespace etu::ui {

struct UiContext {
    Settings& settings;
    ProfileStore& profiles;
    SharedState& shared;
    LagSwitch& lagSwitch;
    KeyBinder keyBinder;

    ConfirmButton confirm;
    MacroId selected = MacroId::Freeze;
    std::array<int, kMacroCount> instances{};
    bool settingsOpen = false;

    const Palette& Colors() const { return profiles.preferences.design.colors; }
    int& InstanceOf(MacroId id) { return instances[static_cast<std::size_t>(id)]; }

    bool IsSelected(MacroId id, int instance) {
        return !settingsOpen && selected == id && InstanceOf(id) == instance;
    }

    void Select(MacroId id, int instance) {
        selected = id;
        InstanceOf(id) = instance;
        settingsOpen = false;
    }
};

}