#pragma once

#include "config/profile_store.hpp"
#include "core/macro_info.hpp"
#include "core/shared_state.hpp"
#include "platform/lag_switch.hpp"
#include "ui/key_binder.hpp"
#include "ui/widgets.hpp"
#include "update/updater.hpp"

namespace etu::ui {

struct UiContext {
    Settings& settings;
    ProfileStore& profiles;
    SharedState& shared;
    LagSwitch& lagSwitch;
    const Updater& updater;
    KeyBinder keyBinder;

    ConfirmButton confirm;
    Category category = Category::General;
    std::array<MacroId, kCategoryCount> selected{MacroId::Freeze, MacroId::PrisonWindow};
    std::array<int, kMacroCount> instances{};
    bool settingsOpen = false;

    const Palette& Colors() const { return profiles.preferences.design.colors; }
    int& InstanceOf(MacroId id) { return instances[static_cast<std::size_t>(id)]; }
    MacroId Selected() const { return selected[static_cast<std::size_t>(category)]; }

    bool IsSelected(MacroId id, int instance) {
        return !settingsOpen && Selected() == id && InstanceOf(id) == instance;
    }

    void Select(MacroId id, int instance) {
        category = InfoOf(id).category;
        selected[static_cast<std::size_t>(category)] = id;
        InstanceOf(id) = instance;
        settingsOpen = false;
    }
};

}