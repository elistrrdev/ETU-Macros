#pragma once

#include "ui/popups.hpp"
#include "ui/profiles_menu.hpp"

namespace etu::ui {

class MainView {
public:
    MainView(Settings& settings, ProfileStore& profiles, SharedState& shared, LagSwitch& lagSwitch, const Updater& updater,
        InputHooks& hooks)
        : context_{settings, profiles, shared, lagSwitch, updater, KeyBinder(shared, hooks)} {}

    void Draw();

private:
    void DrawPanels();

    UiContext context_;
    ProfilesMenu profilesMenu_;
    Popups popups_;
};

}