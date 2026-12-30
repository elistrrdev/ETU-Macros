#pragma once

#include "core/settings.hpp"

namespace etu {

struct MacroInfo {
    const char* title;
    const char* description;
};

const MacroInfo& InfoOf(MacroId id);
std::string InstanceTitle(MacroId id, int instance);

inline constexpr std::array<const char*, 3> kEmotes{"/e dance2", "/e laugh", "/e cheer"};

}