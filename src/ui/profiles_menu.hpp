#pragma once

#include "ui/ui_context.hpp"

namespace etu::ui {

class ProfilesMenu {
public:
    void Draw(UiContext& context, float buttonWidth);

private:
    void DrawPopup(UiContext& context, ImVec2 anchor);
    void DrawActions(UiContext& context);
    void DrawList(UiContext& context, const std::vector<std::string>& names);
    void DrawNameEditor(UiContext& context, const std::string& name);
    void FinishRename(UiContext& context, const std::string& name);
    void Load(UiContext& context, const std::string& name);

    bool open_ = false;
    bool focusEditor_ = false;
    std::string editing_;
    std::string newName_;
    std::string error_;
};

}