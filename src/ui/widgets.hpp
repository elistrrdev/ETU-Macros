#pragma once

#include "ui/style.hpp"

namespace etu::ui {

struct Range {
    int low = 0;
    int high = 60000;
};

inline constexpr Range kDelayRange{0, 60000};
inline constexpr Range kSlotRange{0, 9};
inline constexpr Range kPixelRange{-1000000, 1000000};

void Label(const char* text);
void MutedLabel(const char* text);
void Paragraph(const char* text);
void MutedParagraph(const char* text);
void ColoredParagraph(const Color& color, const char* text);
void Title(const char* text);
void Section(const char* text);
void Tooltip(const char* text);
void Link(const Palette& palette, const char* url);
void RowLabel(const char* label);
bool ResetRequested();

float ToggleWidth(const char* label);
bool Toggle(const char* label, bool& value);
bool IntField(const char* id, int& value, int defaultValue, float width, Range range);
bool DecimalField(const char* id, double& value, double defaultValue, float width, double low, double high);
bool TextField(const char* id, std::string& value, float width);

bool IntRow(const char* label, int& value, int defaultValue, const char* unit = "ms", Range range = kDelayRange);
bool DecimalRow(const char* label, double& value, double defaultValue, const char* unit, double low, double high);
bool SecondsRow(const char* label, float& value, float defaultValue, float high);
bool SliderRow(const char* label, int& value, int defaultValue, Range range, const char* format = "%d");
bool ChoiceRow(const char* label, int& value, int defaultValue, std::initializer_list<const char*> choices);

class ConfirmButton {
public:
    bool Draw(const char* id, const char* label, ImVec2 size);

private:
    ImGuiID armed_ = 0;
    double armedUntil_ = 0.0;
};

}