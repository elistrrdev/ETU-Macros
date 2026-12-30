#pragma once

namespace etu {

using Color = std::array<float, 4>;

struct Palette {
    Color background{};
    Color panel{};
    Color field{};
    Color button{};
    Color accent{};
    Color text{};
    Color textMuted{};
    Color border{};
    Color success{};
    Color warning{};
    Color error{};

    bool operator==(const Palette&) const = default;
};

struct Preset {
    const char* name;
    Palette colors;
};

const std::vector<Preset>& ColorPresets();
const Preset* FindPreset(const Palette& colors);
bool IsDark(const Color& color);
Color Mix(const Color& from, const Color& to, float amount);

inline constexpr int kMaxBorder = 3;
inline constexpr int kMaxRounding = 12;
inline constexpr int kLargestSize = 2;

struct Design {
    Palette colors = ColorPresets().front().colors;
    int border = 1;
    int rounding = 0;
    int spacing = 1;
    int textSize = 1;

    void Sanitize();

    bool operator==(const Design&) const = default;
};

}