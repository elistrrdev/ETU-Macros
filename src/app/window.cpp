#include "app/window.hpp"

#include "app/imgui_input.hpp"
#include "core/version.hpp"
#include "platform/resource_ids.hpp"

#include <dwmapi.h>

namespace etu {

namespace {

constexpr const wchar_t* kClassName = L"ETU-Macros-Window";
constexpr DWORD kStyle = WS_OVERLAPPEDWINDOW;
constexpr float kMinimumWidth = 1080.0f;
constexpr float kMinimumHeight = 620.0f;
constexpr float kDefaultWidth = 1120.0f;
constexpr float kDefaultHeight = 760.0f;
constexpr UINT_PTR kModalTimer = 1;

RECT WorkArea(HMONITOR monitor) {
    MONITORINFO info{};
    info.cbSize = sizeof(info);
    GetMonitorInfoW(monitor, &info);
    return info.rcWork;
}

SIZE FrameSize(UINT dpi) {
    RECT frame{};
    AdjustWindowRectExForDpi(&frame, kStyle, FALSE, 0, dpi);
    return {frame.right - frame.left, frame.bottom - frame.top};
}

RECT InitialArea(const WindowPlacement& placement) {
    const RECT saved{placement.x, placement.y, placement.x + placement.width, placement.y + placement.height};
    if (placement.width > 0 && placement.height > 0 && MonitorFromRect(&saved, MONITOR_DEFAULTTONULL)) {
        return saved;
    }
    const RECT work = WorkArea(MonitorFromPoint({0, 0}, MONITOR_DEFAULTTOPRIMARY));
    const float scale = static_cast<float>(GetDpiForSystem()) / USER_DEFAULT_SCREEN_DPI;
    const int width = std::min(static_cast<int>(kDefaultWidth * scale), static_cast<int>(work.right - work.left));
    const int height = std::min(static_cast<int>(kDefaultHeight * scale), static_cast<int>(work.bottom - work.top));
    const int x = work.left + (work.right - work.left - width) / 2;
    const int y = work.top + (work.bottom - work.top - height) / 2;
    return {x, y, x + width, y + height};
}

COLORREF ToColorRef(const Color& color) {
    const auto channel = [](float value) { return static_cast<BYTE>(std::lround(value * 255.0f)); };
    return RGB(channel(color[0]), channel(color[1]), channel(color[2]));
}

bool IsActivity(UINT message) {
    return (message >= WM_MOUSEFIRST && message <= WM_MOUSELAST) || (message >= WM_KEYFIRST && message <= WM_KEYLAST) ||
        message == WM_MOUSELEAVE || message == WM_SETFOCUS || message == WM_KILLFOCUS || message == WM_SIZE ||
        message == WM_DPICHANGED;
}

}

Window::Window(const WindowPlacement& placement, Events events) : events_(std::move(events)) {
    const HINSTANCE instance = GetModuleHandleW(nullptr);
    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.style = CS_OWNDC | CS_DBLCLKS;
    windowClass.lpfnWndProc = Procedure;
    windowClass.hInstance = instance;
    windowClass.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(resources::kIcon));
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.lpszClassName = kClassName;
    RegisterClassExW(&windowClass);

    const RECT area = InitialArea(placement);
    CreateWindowExW(0, kClassName, kAppNameWide, kStyle, area.left, area.top, area.right - area.left,
        area.bottom - area.top, nullptr, nullptr, instance, this);
    if (handle_) {
        UpdateScale(GetDpiForWindow(handle_));
    }
}

Window::~Window() {
    if (handle_) {
        DestroyWindow(handle_);
    }
}

void Window::BringExistingToFront() {
    if (const HWND existing = FindWindowW(kClassName, nullptr)) {
        if (IsIconic(existing)) {
            ShowWindowAsync(existing, SW_RESTORE);
        }
        SetForegroundWindow(existing);
    }
}

SIZE Window::ClientSize() const {
    RECT client{};
    GetClientRect(handle_, &client);
    return {client.right, client.bottom};
}

WindowPlacement Window::Placement() const {
    RECT area{};
    if (IsIconic(handle_) || IsZoomed(handle_)) {
        WINDOWPLACEMENT placement{};
        placement.length = sizeof(placement);
        GetWindowPlacement(handle_, &placement);
        area = placement.rcNormalPosition;
    } else {
        GetWindowRect(handle_, &area);
    }
    return {area.left, area.top, area.right - area.left, area.bottom - area.top};
}

void Window::Show() {
    ShowWindow(handle_, SW_SHOWNORMAL);
    SetForegroundWindow(handle_);
}

bool Window::PumpMessages() {
    MSG message{};
    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return !closed_;
}

void Window::SetAlwaysOnTop(bool enabled) {
    if (alwaysOnTop_ == enabled) {
        return;
    }
    alwaysOnTop_ = enabled;
    SetWindowPos(handle_, enabled ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

void Window::SetOpacity(float percent) {
    if (opacity_ == percent) {
        return;
    }
    opacity_ = percent;
    const LONG_PTR style = GetWindowLongPtrW(handle_, GWL_EXSTYLE);
    const bool transparent = percent < 100.0f;
    SetWindowLongPtrW(handle_, GWL_EXSTYLE, transparent ? style | WS_EX_LAYERED : style & ~static_cast<LONG_PTR>(WS_EX_LAYERED));
    if (transparent) {
        SetLayeredWindowAttributes(handle_, 0, static_cast<BYTE>(percent * 2.55f), LWA_ALPHA);
    }
}

void Window::SetFrameColor(const Color& color) {
    if (frameColor_ == color) {
        return;
    }
    frameColor_ = color;
    const BOOL dark = IsDark(color);
    const COLORREF caption = ToColorRef(color);
    DwmSetWindowAttribute(handle_, DWMWA_USE_IMMERSIVE_DARK_MODE, &dark, sizeof(dark));
    DwmSetWindowAttribute(handle_, DWMWA_CAPTION_COLOR, &caption, sizeof(caption));
}

void Window::UpdateScale(UINT dpi) {
    const RECT work = WorkArea(MonitorFromWindow(handle_, MONITOR_DEFAULTTONEAREST));
    const SIZE frame = FrameSize(dpi);
    const float widest = static_cast<float>(work.right - work.left - frame.cx) / kMinimumWidth;
    const float tallest = static_cast<float>(work.bottom - work.top - frame.cy) / kMinimumHeight;
    const float wanted = static_cast<float>(dpi) / USER_DEFAULT_SCREEN_DPI;
    scale_ = std::max(0.5f, std::min({wanted, widest, tallest}));
}

void Window::OnMinimumSize(MINMAXINFO& info) const {
    const SIZE frame = FrameSize(GetDpiForWindow(handle_));
    info.ptMinTrackSize.x = static_cast<LONG>(kMinimumWidth * scale_) + frame.cx;
    info.ptMinTrackSize.y = static_cast<LONG>(kMinimumHeight * scale_) + frame.cy;
}

void Window::OnDpiChanged(UINT dpi, const RECT& suggested) {
    UpdateScale(dpi);
    SetWindowPos(handle_, nullptr, suggested.left, suggested.top, suggested.right - suggested.left,
        suggested.bottom - suggested.top, SWP_NOZORDER | SWP_NOACTIVATE);
}

LRESULT CALLBACK Window::Procedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_NCCREATE) {
        auto* self = static_cast<Window*>(reinterpret_cast<const CREATESTRUCTW*>(lParam)->lpCreateParams);
        self->handle_ = window;
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    }
    auto* self = reinterpret_cast<Window*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    return self ? self->OnMessage(message, wParam, lParam) : DefWindowProcW(window, message, wParam, lParam);
}

LRESULT Window::OnMessage(UINT message, WPARAM wParam, LPARAM lParam) {
    activity_ = activity_ || IsActivity(message);
    if (imgui_input::Handle(handle_, message, wParam, lParam)) {
        return 0;
    }
    switch (message) {
    case WM_CLOSE:
        closed_ = true;
        return 0;
    case WM_ENDSESSION:
        if (wParam) {
            events_.save();
        }
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
        ValidateRect(handle_, nullptr);
        events_.redraw();
        return 0;
    case WM_SIZE:
        if (wParam != SIZE_MINIMIZED) {
            events_.redraw();
        }
        return 0;
    case WM_ENTERSIZEMOVE:
        SetTimer(handle_, kModalTimer, USER_TIMER_MINIMUM, nullptr);
        return 0;
    case WM_EXITSIZEMOVE:
        KillTimer(handle_, kModalTimer);
        return 0;
    case WM_TIMER:
        events_.redraw();
        return 0;
    case WM_GETMINMAXINFO:
        OnMinimumSize(*reinterpret_cast<MINMAXINFO*>(lParam));
        return 0;
    case WM_DPICHANGED:
        OnDpiChanged(HIWORD(wParam), *reinterpret_cast<const RECT*>(lParam));
        return 0;
    case WM_SETCURSOR:
        if (LOWORD(lParam) == HTCLIENT && imgui_input::ApplyCursor()) {
            return TRUE;
        }
        break;
    case WM_SYSCOMMAND:
        if ((wParam & 0xFFF0) == SC_KEYMENU) {
            return 0;
        }
        break;
    case WM_NCDESTROY:
        SetWindowLongPtrW(handle_, GWLP_USERDATA, 0);
        return 0;
    default:
        break;
    }
    return DefWindowProcW(handle_, message, wParam, lParam);
}

}