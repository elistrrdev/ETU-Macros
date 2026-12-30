#include "platform/lag_overlay.hpp"

#include "platform/screen.hpp"

#include <span>

namespace etu {

namespace {

constexpr const wchar_t* kClassName = L"ETU-Macros-Overlay";
constexpr DWORD kExtendedStyle = WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_TOPMOST;
constexpr std::wstring_view kOnText = L"Lagswitch ON";
constexpr std::wstring_view kOffText = L"Lagswitch OFF";
constexpr COLORREF kOnColor = RGB(0, 255, 0);
constexpr COLORREF kOffColor = RGB(255, 255, 255);
constexpr COLORREF kEmptyColor = RGB(0, 0, 0);
constexpr COLORREF kMaskColor = RGB(255, 255, 255);
constexpr DWORD kOpaque = 0xFF000000;
constexpr int kExtraTextSize = 15;
constexpr int kFontUnits = 2048;
constexpr int kFontLineUnits = 2332;
constexpr int kPaddingShare = 50;
constexpr int kLeastPadding = 2;

struct ObjectDeleter {
    void operator()(void* object) const { DeleteObject(object); }
};

struct CanvasDeleter {
    void operator()(HDC canvas) const { DeleteDC(canvas); }
};

using UniqueObject = std::unique_ptr<void, ObjectDeleter>;
using UniqueCanvas = std::unique_ptr<std::remove_pointer_t<HDC>, CanvasDeleter>;

class Selection {
public:
    Selection(HDC canvas, HGDIOBJ object) : canvas_(canvas), before_(SelectObject(canvas, object)) {}
    ~Selection() { SelectObject(canvas_, before_); }
    Selection(const Selection&) = delete;
    Selection& operator=(const Selection&) = delete;

private:
    HDC canvas_;
    HGDIOBJ before_;
};

bool RegisterOverlayClass() {
    WNDCLASSEXW description{};
    description.cbSize = sizeof(description);
    description.lpfnWndProc = DefWindowProcW;
    description.hInstance = GetModuleHandleW(nullptr);
    description.lpszClassName = kClassName;
    return RegisterClassExW(&description) != 0;
}

UniqueObject MakeFont(int textSize) {
    const int height = -MulDiv(textSize + kExtraTextSize, kFontUnits, kFontLineUnits);
    return UniqueObject(CreateFontW(height, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_OUTLINE_PRECIS,
        CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, VARIABLE_PITCH, L"Lucida Sans Unicode"));
}

SIZE Measure(HDC canvas, std::wstring_view text) {
    SIZE size{};
    GetTextExtentPoint32W(canvas, text.data(), static_cast<int>(text.size()), &size);
    return size;
}

SIZE WindowSize(HDC canvas) {
    const SIZE text = Measure(canvas, kOffText);
    const int padding = std::max<int>((text.cx + text.cy) / kPaddingShare, kLeastPadding);
    return {text.cx + padding * 2, text.cy + padding * 2};
}

UniqueObject MakeBitmap(HDC canvas, SIZE size, std::span<DWORD>& pixels) {
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = size.cx;
    info.bmiHeader.biHeight = -size.cy;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    UniqueObject bitmap(CreateDIBSection(canvas, &info, DIB_RGB_COLORS, &bits, nullptr, 0));
    if (bitmap) {
        pixels = {static_cast<DWORD*>(bits), static_cast<std::size_t>(size.cx) * static_cast<std::size_t>(size.cy)};
    }
    return bitmap;
}

void Paint(HDC canvas, SIZE size, std::wstring_view text, COLORREF background, COLORREF color) {
    const RECT area{0, 0, size.cx, size.cy};
    const UniqueObject brush(CreateSolidBrush(background));
    FillRect(canvas, &area, static_cast<HBRUSH>(brush.get()));
    SetBkMode(canvas, TRANSPARENT);
    SetTextColor(canvas, color);
    const SIZE extent = Measure(canvas, text);
    TextOutW(canvas, (size.cx - extent.cx) / 2, (size.cy - extent.cy) / 2, text.data(), static_cast<int>(text.size()));
    GdiFlush();
}

void MakeOpaque(std::span<DWORD> pixels) {
    for (DWORD& pixel : pixels) {
        pixel |= kOpaque;
    }
}

void KeepOnlyLetters(std::span<DWORD> pixels, COLORREF color) {
    for (DWORD& pixel : pixels) {
        const DWORD coverage = (pixel >> 16) & 0xFF;
        const DWORD red = GetRValue(color) * coverage / 255;
        const DWORD green = GetGValue(color) * coverage / 255;
        const DWORD blue = GetBValue(color) * coverage / 255;
        pixel = (coverage << 24) | (red << 16) | (green << 8) | blue;
    }
}

COLORREF ToColorRef(const std::array<float, 3>& color) {
    const auto channel = [&color](std::size_t index) { return static_cast<BYTE>(color[index] * 255.0f); };
    return RGB(channel(0), channel(1), channel(2));
}

}

LagOverlay::~LagOverlay() {
    Hide();
}

void LagOverlay::Update(const LagSwitchSettings& settings, bool running, bool blocking) {
    if (!settings.overlay || !running || (settings.overlayHideInactive && !blocking)) {
        Hide();
        return;
    }
    if (!window_ && !Show()) {
        return;
    }
    const Look look = LookOf(settings, blocking);
    if (drawn_ != look && Draw(look)) {
        drawn_ = look;
    }
}

LagOverlay::Look LagOverlay::LookOf(const LagSwitchSettings& settings, bool blocking) {
    Look look{};
    look.position = {settings.overlayX == -1 ? platform::DefaultOverlayX() : settings.overlayX, settings.overlayY};
    look.textSize = settings.overlaySize;
    look.blocking = blocking;
    if (settings.overlayBackground) {
        look.background = ToColorRef(settings.overlayColor);
    }
    return look;
}

bool LagOverlay::Show() {
    [[maybe_unused]] static const bool registered = RegisterOverlayClass();
    window_ = CreateWindowExW(kExtendedStyle, kClassName, L"", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (window_) {
        ShowWindow(window_, SW_SHOWNOACTIVATE);
    }
    return window_ != nullptr;
}

void LagOverlay::Hide() {
    if (window_) {
        DestroyWindow(window_);
        window_ = nullptr;
    }
    drawn_.reset();
}

bool LagOverlay::Draw(const Look& look) const {
    const UniqueCanvas canvas(CreateCompatibleDC(nullptr));
    const UniqueObject font = MakeFont(look.textSize);
    if (!canvas || !font) {
        return false;
    }
    const Selection selectedFont(canvas.get(), font.get());
    SIZE size = WindowSize(canvas.get());
    std::span<DWORD> pixels;
    const UniqueObject bitmap = MakeBitmap(canvas.get(), size, pixels);
    if (!bitmap) {
        return false;
    }
    const Selection selectedBitmap(canvas.get(), bitmap.get());

    const std::wstring_view text = look.blocking ? kOnText : kOffText;
    const COLORREF color = look.blocking ? kOnColor : kOffColor;
    Paint(canvas.get(), size, text, look.background.value_or(kEmptyColor), look.background ? color : kMaskColor);
    if (look.background) {
        MakeOpaque(pixels);
    } else {
        KeepOnlyLetters(pixels, color);
    }

    POINT position = look.position;
    POINT source{};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    return UpdateLayeredWindow(window_, nullptr, &position, &size, canvas.get(), &source, 0, &blend, ULW_ALPHA) != FALSE;
}

}