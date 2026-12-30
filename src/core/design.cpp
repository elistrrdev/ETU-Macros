#include "core/design.hpp"

namespace etu {

namespace {

constexpr Color Rgb(unsigned int hex) {
    return {static_cast<float>(hex >> 16 & 0xFF) / 255.0f, static_cast<float>(hex >> 8 & 0xFF) / 255.0f,
        static_cast<float>(hex & 0xFF) / 255.0f, 1.0f};
}

}

const std::vector<Preset>& ColorPresets() {
    static const std::vector<Preset> presets{
        {"Graphite",
            {Rgb(0x232323), Rgb(0x1C1C1C), Rgb(0x161616), Rgb(0x383838), Rgb(0xCF4231), Rgb(0xE6E6E6), Rgb(0xA8A8A8),
                Rgb(0x3F3F3F), Rgb(0x7BB661), Rgb(0xE0A03C), Rgb(0xEF6A5A)}},
        {"Light",
            {Rgb(0xF5F5F5), Rgb(0xE9E9E9), Rgb(0xFFFFFF), Rgb(0xDCDCDC), Rgb(0xC93D2C), Rgb(0x1C1C1C), Rgb(0x5A5A5A),
                Rgb(0xB8B8B8), Rgb(0x2A6E2D), Rgb(0x8F5400), Rgb(0xB3261E)}},
        {"Paper",
            {Rgb(0xF6F2EA), Rgb(0xECE5D8), Rgb(0xFFFDF8), Rgb(0xE0D6C6), Rgb(0xB93A2A), Rgb(0x2B2320), Rgb(0x655A50),
                Rgb(0xBFB3A2), Rgb(0x3F7030), Rgb(0x855200), Rgb(0xA8281C)}},
        {"Slate",
            {Rgb(0x22272E), Rgb(0x1B2026), Rgb(0x161A1F), Rgb(0x36404B), Rgb(0x3A76A9), Rgb(0xE4E8EC), Rgb(0xA3ADB8),
                Rgb(0x3B444E), Rgb(0x7BB661), Rgb(0xE0A03C), Rgb(0xEF6A5A)}},
        {"Forest",
            {Rgb(0x1F2620), Rgb(0x191F1A), Rgb(0x141914), Rgb(0x344036), Rgb(0x447D42), Rgb(0xE4EAE2), Rgb(0xA5B0A4),
                Rgb(0x3A463B), Rgb(0x86C06A), Rgb(0xE0A03C), Rgb(0xEF6A5A)}},
        {"Plum",
            {Rgb(0x262129), Rgb(0x1F1B22), Rgb(0x19161B), Rgb(0x40384A), Rgb(0x8A5A9E), Rgb(0xEAE5ED), Rgb(0xB0A6B5),
                Rgb(0x463E4D), Rgb(0x7BB661), Rgb(0xE0A03C), Rgb(0xEF6A5A)}},
        {"Cyberpunk",
            {Rgb(0x1A1A26), Rgb(0x0D0D1A), Rgb(0x262633), Rgb(0x2E2E42), Rgb(0x007D9E), Rgb(0xE6E6FF), Rgb(0x9999CC),
                Rgb(0x006699), Rgb(0x00FF80), Rgb(0xFF8000), Rgb(0xFF3366)}},
        {"High Contrast",
            {Rgb(0x000000), Rgb(0x0A0A0A), Rgb(0x000000), Rgb(0x262626), Rgb(0xFFD400), Rgb(0xFFFFFF), Rgb(0xCCCCCC),
                Rgb(0x8A8A8A), Rgb(0x5CFF5C), Rgb(0xFFB000), Rgb(0xFF7A6B)}},
    };
    return presets;
}

const Preset* FindPreset(const Palette& colors) {
    for (const Preset& preset : ColorPresets()) {
        if (preset.colors == colors) {
            return &preset;
        }
    }
    return nullptr;
}

bool IsDark(const Color& color) {
    return color[0] * 0.299f + color[1] * 0.587f + color[2] * 0.114f < 0.55f;
}

Color Mix(const Color& from, const Color& to, float amount) {
    Color result = from;
    for (std::size_t channel = 0; channel < 3; ++channel) {
        result[channel] += (to[channel] - from[channel]) * amount;
    }
    return result;
}

void Design::Sanitize() {
    for (Color* color : {&colors.background, &colors.panel, &colors.field, &colors.button, &colors.accent, &colors.text,
             &colors.textMuted, &colors.border, &colors.success, &colors.warning, &colors.error}) {
        for (float& channel : *color) {
            channel = std::isfinite(channel) ? std::clamp(channel, 0.0f, 1.0f) : 0.0f;
        }
        color->back() = 1.0f;
    }
    border = std::clamp(border, 0, kMaxBorder);
    rounding = std::clamp(rounding, 0, kMaxRounding);
    spacing = std::clamp(spacing, 0, kLargestSize);
    textSize = std::clamp(textSize, 0, kLargestSize);
}

}