#pragma once

#include "ui/ui_context.hpp"

namespace etu::ui {

class Popups {
public:
    void Draw(UiContext& context);

private:
    void DrawAdminPopup(UiContext& context);
    void DrawErrorPopup(UiContext& context);

    std::string shownError_;
};

}