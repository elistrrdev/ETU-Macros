#pragma once

#include "ui/ui_context.hpp"

namespace etu::ui {

class TopBar {
public:
    TopBar(UiContext& context, float width);

    float Height() const;
    void Draw() const;

private:
    struct Item {
        float width;
        std::function<void()> draw;
        bool startsRow = false;
    };

    void AddToggle(const char* label, bool& value, const char* help, std::function<void()> changed = {});
    void AddField(const char* label, float width, std::function<void()> draw);
    void BreakIntoRows(float width);

    std::vector<Item> items_;
    int rows_ = 1;
};

}