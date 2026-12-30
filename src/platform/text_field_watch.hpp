#pragma once

namespace etu {

class TextFieldWatch {
public:
    TextFieldWatch();

    void Watch(bool enabled) { enabled_.store(enabled, std::memory_order_release); }
    bool IsActive() const { return active_.load(std::memory_order_acquire); }

private:
    void Run(std::stop_token stop);

    std::atomic<bool> enabled_{false};
    std::atomic<bool> active_{false};
    std::jthread thread_;
};

std::optional<bool> IsTextInputOpen(HWND window);

}