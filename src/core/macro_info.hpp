#pragma once

#include "core/settings.hpp"

namespace etu {

enum class Category {
    General,
    PrisonLife,
    Count
};

inline constexpr int kCategoryCount = static_cast<int>(Category::Count);

struct MacroInfo {
    const char* title;
    const char* description;
    Category category = Category::General;
};

const MacroInfo& InfoOf(MacroId id);
const char* CategoryTitle(Category category);
std::string InstanceTitle(MacroId id, int instance);

inline constexpr std::array<const char*, 3> kEmotes{"/e dance2", "/e laugh", "/e cheer"};

}