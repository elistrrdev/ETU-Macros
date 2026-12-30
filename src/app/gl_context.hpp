#pragma once

namespace etu {

class GlContext {
public:
    explicit GlContext(HWND window);
    ~GlContext();
    GlContext(const GlContext&) = delete;
    GlContext& operator=(const GlContext&) = delete;

    bool IsReady() const { return ready_; }
    void Clear(int width, int height) const;
    void Present() const;

private:
    HWND window_ = nullptr;
    HDC device_ = nullptr;
    HGLRC context_ = nullptr;
    bool ready_ = false;
};

}