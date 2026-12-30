#include "app/gl_context.hpp"

#include <GL/gl.h>

namespace etu {

namespace {

constexpr int kNeededMajorVersion = 3;

bool HasNeededVersion() {
    const auto* version = reinterpret_cast<const char*>(glGetString(GL_VERSION));
    return version && std::atoi(version) >= kNeededMajorVersion;
}

void DisableVerticalSync() {
    using SwapInterval = BOOL(WINAPI*)(int);
    if (const auto call = reinterpret_cast<SwapInterval>(reinterpret_cast<void*>(wglGetProcAddress("wglSwapIntervalEXT")))) {
        call(0);
    }
}

}

GlContext::GlContext(HWND window) : window_(window), device_(GetDC(window)) {
    PIXELFORMATDESCRIPTOR format{};
    format.nSize = sizeof(format);
    format.nVersion = 1;
    format.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    format.iPixelType = PFD_TYPE_RGBA;
    format.cColorBits = 32;
    const int index = ChoosePixelFormat(device_, &format);
    if (index == 0 || !SetPixelFormat(device_, index, &format)) {
        return;
    }
    context_ = wglCreateContext(device_);
    if (!context_ || !wglMakeCurrent(device_, context_)) {
        return;
    }
    ready_ = HasNeededVersion();
    DisableVerticalSync();
}

GlContext::~GlContext() {
    wglMakeCurrent(nullptr, nullptr);
    if (context_) {
        wglDeleteContext(context_);
    }
    ReleaseDC(window_, device_);
}

void GlContext::Clear(int width, int height) const {
    glViewport(0, 0, width, height);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
}

void GlContext::Present() const {
    SwapBuffers(device_);
}

}