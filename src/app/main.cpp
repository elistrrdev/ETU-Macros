#include "app/application.hpp"
#include "core/version.hpp"
#include "platform/system.hpp"

namespace {

constexpr const wchar_t* kMutexName = L"Local\\ETU-Macros";
constexpr DWORD kRestartWaitMs = 15000;

class SingleInstance {
public:
    explicit SingleInstance(DWORD waitMs) : mutex_(CreateMutexW(nullptr, FALSE, kMutexName)) {
        const DWORD result = mutex_ ? WaitForSingleObject(mutex_, waitMs) : WAIT_FAILED;
        owned_ = result == WAIT_OBJECT_0 || result == WAIT_ABANDONED;
    }

    ~SingleInstance() {
        if (owned_) {
            ReleaseMutex(mutex_);
        }
        if (mutex_) {
            CloseHandle(mutex_);
        }
    }

    SingleInstance(const SingleInstance&) = delete;
    SingleInstance& operator=(const SingleInstance&) = delete;

    bool IsFirst() const { return owned_; }

private:
    HANDLE mutex_ = nullptr;
    bool owned_ = false;
};

using etu::ExitReason;

ExitReason RunOnce(DWORD waitMs) {
    const SingleInstance instance(waitMs);
    if (!instance.IsFirst()) {
        etu::Window::BringExistingToFront();
        return ExitReason::Closed;
    }
    etu::Application application;
    if (!application.IsReady()) {
        MessageBoxW(nullptr, L"ETU Macros needs OpenGL 3.0. Please install the driver of your graphics card.",
            etu::kAppNameWide, MB_OK | MB_ICONERROR);
        return ExitReason::Closed;
    }
    application.Run();
    return application.Reason();
}

bool IsFinished(ExitReason reason) {
    switch (reason) {
    case ExitReason::RestartAsAdmin: return etu::platform::RestartAsAdmin();
    case ExitReason::RestartForUpdate: return etu::platform::Restart();
    default: return true;
    }
}

}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR arguments, int) {
    const bool restarted = std::wstring_view(arguments).find(etu::platform::kRestartedArgument) != std::wstring_view::npos;
    DWORD waitMs = restarted ? kRestartWaitMs : 0;
    while (!IsFinished(RunOnce(waitMs))) {
        waitMs = 0;
    }
    return 0;
}