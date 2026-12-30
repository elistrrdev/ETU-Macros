#pragma once

#include "core/design.hpp"

namespace etu {

struct WindowPlacement {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;

    bool operator==(const WindowPlacement&) const = default;
};

struct Preferences {
    Design design;
    WindowPlacement window;
    bool skipAdminPopup = false;
    bool searchUpdates = true;

    bool operator==(const Preferences&) const = default;
};

}