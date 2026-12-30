#pragma once

#include "core/design.hpp"

#include <imgui.h>

namespace etu::ui {

void ApplyStyle(const Design& design, float scale);
ImVec4 ToVec(const Color& color);
ImVec4 TextOn(const Color& color);
float Px(float value);
float BorderWidth();

}