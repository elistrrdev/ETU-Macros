#pragma once

#include "config/preferences.hpp"

namespace etu {

class Window {
public:
    struct Events {
        std::function<void()> redraw;
        std::function<void()> save;
    };

    Window(const WindowPlacement& placement, Events events);
    ~Window();
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    static void BringExistingToFront();

    HWND Handle() const { return handle_; }
    float Scale() const { return scale_; }
    SIZE ClientSize() const;
    WindowPlacement Placement() const;
    bool IsMinimized() const { return IsIconic(handle_) != FALSE; }

    void Show();
    void Close() { closed_ = true; }
    bool PumpMessages();
    bool TakeActivity() { return std::exchange(activity_, false); }
    void SetAlwaysOnTop(bool enabled);
    void SetOpacity(float percent);
    void SetFrameColor(const Color& color);

private:
    static LRESULT CALLBACK Procedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
    LRESULT OnMessage(UINT message, WPARAM wParam, LPARAM lParam);
    void OnMinimumSize(MINMAXINFO& info) const;
    void OnDpiChanged(UINT dpi, const RECT& suggested);
    void UpdateScale(UINT dpi);

    HWND handle_ = nullptr;
    Events events_;
    float scale_ = 1.0f;
    bool closed_ = false;
    bool activity_ = true;
    bool alwaysOnTop_ = false;
    float opacity_ = 100.0f;
    std::optional<Color> frameColor_;
};

}