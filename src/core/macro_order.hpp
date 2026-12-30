#pragma once

#include "core/macro_info.hpp"

namespace etu {

bool HasDefaultOrder(const Settings& settings, Category category);
void ResetOrder(Settings& settings, Category category);

}