#include "platform/timing.hpp"

#include <timeapi.h>

namespace etu {

namespace {

constexpr UINT kTimerPeriodMs = 1;

bool DisableThrottling(ULONG features) {
    PROCESS_POWER_THROTTLING_STATE state{};
    state.Version = PROCESS_POWER_THROTTLING_CURRENT_VERSION;
    state.ControlMask = features;
    return SetProcessInformation(GetCurrentProcess(), ProcessPowerThrottling, &state, sizeof(state)) != FALSE;
}

}

PreciseTimers::PreciseTimers() {
    timeBeginPeriod(kTimerPeriodMs);
    constexpr ULONG kSpeed = PROCESS_POWER_THROTTLING_EXECUTION_SPEED;
    if (!DisableThrottling(kSpeed | PROCESS_POWER_THROTTLING_IGNORE_TIMER_RESOLUTION)) {
        DisableThrottling(kSpeed);
    }
}

PreciseTimers::~PreciseTimers() {
    timeEndPeriod(kTimerPeriodMs);
}

void Wait(int milliseconds) {
    if (milliseconds > 0) {
        std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
    }
}

}