#pragma once

#include "app/gl_context.hpp"
#include "app/window.hpp"
#include "config/profile_store.hpp"
#include "core/shared_state.hpp"
#include "macros/engine.hpp"
#include "platform/lag_overlay.hpp"
#include "platform/lag_switch.hpp"
#include "platform/timing.hpp"
#include "ui/imgui_session.hpp"
#include "ui/main_view.hpp"

namespace etu {

class Application {
public:
    Application();

    bool IsReady() const { return window_.Handle() && graphics_.IsReady() && renderer_.IsReady(); }
    void Run();
    bool WantsAdminRestart() const { return adminRestart_; }

private:
    using Clock = std::chrono::steady_clock;

    void Redraw();
    void DrawFrame();
    void ApplyChanges();
    void SaveWhenIdle();
    void Save();
    bool IsBusy() const;
    Clock::duration NextWait() const;

    PreciseTimers timers_;
    ProfileStore profiles_;
    Settings settings_;
    Settings savedSettings_;
    Settings publishedSettings_;
    Preferences savedPreferences_;

    bool running_ = false;
    bool drawing_ = false;
    bool adminRestart_ = false;

    ui::ImGuiSession imgui_;
    Window window_;
    GlContext graphics_;
    ui::ImGuiRenderer renderer_;

    SharedState shared_;
    InputHooks hooks_;
    LagSwitch lagSwitch_;
    LagOverlay overlay_;
    ui::MainView view_;

    Clock::time_point activeUntil_{};
    Clock::time_point lastFrame_{};
    std::optional<Clock::time_point> changedAt_;
};

}