#include "app/application.hpp"

#include "platform/system.hpp"

namespace etu {

using namespace std::chrono_literals;

namespace {

constexpr auto kActiveFrame = 16ms;
constexpr auto kIdleFrame = 125ms;
constexpr auto kOverlayFrame = 15ms;
constexpr auto kActiveTime = 250ms;
constexpr auto kSaveDelay = 1s;
constexpr const wchar_t* kSettingsFile = L"ETUSettings.json";

}

Application::Application()
    : profiles_(platform::ExecutableFolder() / kSettingsFile), settings_(profiles_.Open()), savedSettings_(settings_),
      publishedSettings_(settings_), savedPreferences_(profiles_.preferences),
      window_(profiles_.preferences.window, {[this] { Redraw(); }, [this] { Save(); }}), graphics_(window_.Handle()),
      renderer_(graphics_.IsReady()), view_(settings_, profiles_, shared_, lagSwitch_, updater_, hooks_) {
    WinDivertLibrary::RemoveFiles();
    shared_.Publish(settings_);
}

void Application::Run() {
    auto engine = std::make_unique<MacroEngine>(shared_, hooks_, lagSwitch_);
    running_ = true;
    window_.SetOpacity(settings_.global.opacity);
    window_.SetAlwaysOnTop(settings_.global.alwaysOnTop);
    window_.SetFrameColor(profiles_.preferences.design.colors.panel);
    window_.Show();
    updater_.Start(profiles_.preferences.searchUpdates);

    while (window_.PumpMessages()) {
        const auto now = Clock::now();
        if (window_.TakeActivity() || IsBusy()) {
            activeUntil_ = now + kActiveTime;
        }
        const auto interval = now < activeUntil_ ? Clock::duration(kActiveFrame) : Clock::duration(kIdleFrame);
        if (now - lastFrame_ >= interval) {
            Redraw();
        }
        overlay_.Update(settings_.lagSwitch, lagSwitch_.IsRunning(), lagSwitch_.IsBlocking());

        const auto wait = std::chrono::ceil<std::chrono::milliseconds>(NextWait());
        if (wait > 0ms) {
            MsgWaitForMultipleObjectsEx(0, nullptr, static_cast<DWORD>(wait.count()), QS_ALLINPUT, MWMO_INPUTAVAILABLE);
        }
    }

    running_ = false;
    engine.reset();
    lagSwitch_.Stop();
    Save();
}

bool Application::IsBusy() const {
    return shared_.bindingKey.load(std::memory_order_acquire) || imgui_.IsInteracting();
}

Application::Clock::duration Application::NextWait() const {
    const auto now = Clock::now();
    const auto interval = now < activeUntil_ ? Clock::duration(kActiveFrame) : Clock::duration(kIdleFrame);
    const auto wait = lastFrame_ + interval - now;
    const bool overlayUsed = settings_.lagSwitch.overlay && lagSwitch_.IsRunning();
    return overlayUsed ? std::min(wait, Clock::duration(kOverlayFrame)) : wait;
}

void Application::Redraw() {
    if (!running_ || drawing_) {
        return;
    }
    drawing_ = true;
    lastFrame_ = Clock::now();
    if (!window_.IsMinimized()) {
        DrawFrame();
    }
    shared_.typing.store(imgui_.IsTyping() && GetForegroundWindow() == window_.Handle(), std::memory_order_release);
    ApplyChanges();
    SaveWhenIdle();
    drawing_ = false;
}

void Application::DrawFrame() {
    const SIZE size = window_.ClientSize();
    if (size.cx <= 0 || size.cy <= 0) {
        return;
    }
    renderer_.BeginFrame(size, window_.Scale(), profiles_.preferences.design);
    view_.Draw();
    graphics_.Clear(size.cx, size.cy);
    renderer_.EndFrame();
    graphics_.Present();
}

void Application::ApplyChanges() {
    if (settings_ != publishedSettings_) {
        shared_.Publish(settings_);
        publishedSettings_ = settings_;
    }
    window_.SetOpacity(settings_.global.opacity);
    window_.SetAlwaysOnTop(settings_.global.alwaysOnTop);
    window_.SetFrameColor(profiles_.preferences.design.colors.panel);
    RestartWhenAsked();
}

void Application::RestartWhenAsked() {
    if (exitReason_ != ExitReason::Closed) {
        return;
    }
    if (shared_.restartAsAdmin.exchange(false, std::memory_order_acq_rel)) {
        Exit(ExitReason::RestartAsAdmin);
        return;
    }
    const bool asked = shared_.restartForUpdate.exchange(false, std::memory_order_acq_rel);
    if ((asked || IsUnused()) && updater_.Current().state == Updater::State::Ready) {
        Exit(ExitReason::RestartForUpdate);
    }
}

bool Application::IsUnused() const {
    return !shared_.robloxFound.load(std::memory_order_acquire) && !lagSwitch_.IsRunning() && !IsBusy();
}

void Application::Exit(ExitReason reason) {
    exitReason_ = reason;
    window_.Close();
}

void Application::SaveWhenIdle() {
    profiles_.preferences.window = window_.Placement();
    if (settings_ == savedSettings_ && profiles_.preferences == savedPreferences_ && !profiles_.HasListChanges()) {
        changedAt_.reset();
        return;
    }
    const auto now = Clock::now();
    if (!changedAt_) {
        changedAt_ = now;
    }
    if (now - *changedAt_ >= kSaveDelay) {
        Save();
        changedAt_.reset();
    }
}

void Application::Save() {
    profiles_.preferences.window = window_.Placement();
    profiles_.SaveActive(settings_);
    profiles_.Flush();
    savedSettings_ = settings_;
    savedPreferences_ = profiles_.preferences;
}

}