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
#include "update/updater.hpp"

namespace etu {

enum class ExitReason { Closed, RestartAsAdmin, RestartForUpdate };

class Application {
public:
    Application();

    bool IsReady() const { return window_.Handle() && graphics_.IsReady() && renderer_.IsReady(); }
    void Run();
    ExitReason Reason() const { return exitReason_; }

private:
    using Clock = std::chrono::steady_clock;

    void Redraw();
    void DrawFrame();
    void ApplyChanges();
    void RestartWhenAsked();
    bool IsUnused() const;
    void Exit(ExitReason reason);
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
    ExitReason exitReason_ = ExitReason::Closed;

    ui::ImGuiSession imgui_;
    Window window_;
    GlContext graphics_;
    ui::ImGuiRenderer renderer_;

    SharedState shared_;
    InputHooks hooks_;
    LagSwitch lagSwitch_;
    LagOverlay overlay_;
    Updater updater_;
    ui::MainView view_;

    Clock::time_point activeUntil_{};
    Clock::time_point lastFrame_{};
    std::optional<Clock::time_point> changedAt_;
};

}