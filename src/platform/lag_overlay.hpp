#pragma once

#include "core/settings.hpp"

namespace etu {

class LagOverlay {
public:
    LagOverlay() = default;
    ~LagOverlay();
    LagOverlay(const LagOverlay&) = delete;
    LagOverlay& operator=(const LagOverlay&) = delete;

    void Update(const LagSwitchSettings& settings, bool running, bool blocking);

private:
    struct Look {
        POINT position;
        int textSize;
        bool blocking;
        std::optional<COLORREF> background;

        bool operator==(const Look& other) const {
            return position.x == other.position.x && position.y == other.position.y && textSize == other.textSize &&
                blocking == other.blocking && background == other.background;
        }
    };

    static Look LookOf(const LagSwitchSettings& settings, bool blocking);
    bool Show();
    void Hide();
    bool Draw(const Look& look) const;

    HWND window_ = nullptr;
    std::optional<Look> drawn_;
};

}