#include "app/imgui_input.hpp"

#include <imgui.h>
#include <windowsx.h>

namespace etu::imgui_input {

namespace {

ImGuiKey ToImGuiKey(WPARAM key) {
    if (key >= '0' && key <= '9') {
        return static_cast<ImGuiKey>(ImGuiKey_0 + static_cast<int>(key - '0'));
    }
    if (key >= 'A' && key <= 'Z') {
        return static_cast<ImGuiKey>(ImGuiKey_A + static_cast<int>(key - 'A'));
    }
    if (key >= VK_NUMPAD0 && key <= VK_NUMPAD9) {
        return static_cast<ImGuiKey>(ImGuiKey_Keypad0 + static_cast<int>(key - VK_NUMPAD0));
    }
    switch (key) {
    case VK_TAB: return ImGuiKey_Tab;
    case VK_LEFT: return ImGuiKey_LeftArrow;
    case VK_RIGHT: return ImGuiKey_RightArrow;
    case VK_UP: return ImGuiKey_UpArrow;
    case VK_DOWN: return ImGuiKey_DownArrow;
    case VK_PRIOR: return ImGuiKey_PageUp;
    case VK_NEXT: return ImGuiKey_PageDown;
    case VK_HOME: return ImGuiKey_Home;
    case VK_END: return ImGuiKey_End;
    case VK_INSERT: return ImGuiKey_Insert;
    case VK_DELETE: return ImGuiKey_Delete;
    case VK_BACK: return ImGuiKey_Backspace;
    case VK_SPACE: return ImGuiKey_Space;
    case VK_RETURN: return ImGuiKey_Enter;
    case VK_ESCAPE: return ImGuiKey_Escape;
    default: return ImGuiKey_None;
    }
}

void UpdateModifiers() {
    ImGuiIO& io = ImGui::GetIO();
    io.AddKeyEvent(ImGuiMod_Ctrl, (GetKeyState(VK_CONTROL) & 0x8000) != 0);
    io.AddKeyEvent(ImGuiMod_Shift, (GetKeyState(VK_SHIFT) & 0x8000) != 0);
    io.AddKeyEvent(ImGuiMod_Alt, (GetKeyState(VK_MENU) & 0x8000) != 0);
}

void OnMouseButton(HWND window, int button, bool down) {
    constexpr WPARAM buttons = MK_LBUTTON | MK_RBUTTON | MK_MBUTTON;
    if (down) {
        SetCapture(window);
    } else if (GetCapture() == window) {
        const bool left = (GetKeyState(VK_LBUTTON) & 0x8000) != 0;
        const bool right = (GetKeyState(VK_RBUTTON) & 0x8000) != 0;
        const bool middle = (GetKeyState(VK_MBUTTON) & 0x8000) != 0;
        const WPARAM held = (left ? MK_LBUTTON : 0) | (right ? MK_RBUTTON : 0) | (middle ? MK_MBUTTON : 0);
        if ((held & buttons) == 0) {
            ReleaseCapture();
        }
    }
    ImGui::GetIO().AddMouseButtonEvent(button, down);
}

void OnMouseMove(HWND window, LPARAM lParam) {
    TRACKMOUSEEVENT track{sizeof(track), TME_LEAVE, window, 0};
    TrackMouseEvent(&track);
    ImGui::GetIO().AddMousePosEvent(static_cast<float>(GET_X_LPARAM(lParam)), static_cast<float>(GET_Y_LPARAM(lParam)));
}

}

bool Handle(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    ImGuiIO& io = ImGui::GetIO();
    switch (message) {
    case WM_MOUSEMOVE: OnMouseMove(window, lParam); return true;
    case WM_MOUSELEAVE: io.AddMousePosEvent(-FLT_MAX, -FLT_MAX); return true;
    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK: OnMouseButton(window, ImGuiMouseButton_Left, true); return true;
    case WM_LBUTTONUP: OnMouseButton(window, ImGuiMouseButton_Left, false); return true;
    case WM_RBUTTONDOWN:
    case WM_RBUTTONDBLCLK: OnMouseButton(window, ImGuiMouseButton_Right, true); return true;
    case WM_RBUTTONUP: OnMouseButton(window, ImGuiMouseButton_Right, false); return true;
    case WM_MBUTTONDOWN:
    case WM_MBUTTONDBLCLK: OnMouseButton(window, ImGuiMouseButton_Middle, true); return true;
    case WM_MBUTTONUP: OnMouseButton(window, ImGuiMouseButton_Middle, false); return true;
    case WM_MOUSEWHEEL:
        io.AddMouseWheelEvent(0.0f, static_cast<float>(GET_WHEEL_DELTA_WPARAM(wParam)) / WHEEL_DELTA);
        return true;
    case WM_MOUSEHWHEEL:
        io.AddMouseWheelEvent(-static_cast<float>(GET_WHEEL_DELTA_WPARAM(wParam)) / WHEEL_DELTA, 0.0f);
        return true;
    case WM_KEYDOWN:
    case WM_KEYUP:
    case WM_SYSKEYDOWN:
    case WM_SYSKEYUP: {
        UpdateModifiers();
        const ImGuiKey key = ToImGuiKey(wParam);
        if (key != ImGuiKey_None) {
            io.AddKeyEvent(key, message == WM_KEYDOWN || message == WM_SYSKEYDOWN);
        }
        return message == WM_KEYDOWN || message == WM_KEYUP;
    }
    case WM_CHAR:
        io.AddInputCharacterUTF16(static_cast<ImWchar16>(wParam));
        return true;
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
        io.AddFocusEvent(message == WM_SETFOCUS);
        return false;
    default:
        return false;
    }
}

bool ApplyCursor() {
    LPCWSTR name = IDC_ARROW;
    switch (ImGui::GetMouseCursor()) {
    case ImGuiMouseCursor_TextInput: name = IDC_IBEAM; break;
    case ImGuiMouseCursor_Hand: name = IDC_HAND; break;
    case ImGuiMouseCursor_ResizeAll: name = IDC_SIZEALL; break;
    case ImGuiMouseCursor_ResizeEW: name = IDC_SIZEWE; break;
    case ImGuiMouseCursor_ResizeNS: name = IDC_SIZENS; break;
    case ImGuiMouseCursor_NotAllowed: name = IDC_NO; break;
    default: break;
    }
    SetCursor(LoadCursorW(nullptr, name));
    return true;
}

}