#include "macros/catalog.hpp"

#include "core/camera_math.hpp"
#include "macros/actions.hpp"
#include "macros/busy_flag.hpp"
#include "platform/input.hpp"
#include "platform/timing.hpp"

namespace etu {

namespace {

constexpr Hotkey kJumpKey = VK_SPACE;
constexpr Hotkey kCrouchKey = 'C';
constexpr int kReleaseDelayMs = 50;

struct Launch {
    PrisonLaunchSettings timing;
    Roblox::Processes targets;
    int spinPixels;
    int turnPixels;
    int fps;
};

struct LaunchKind {
    PrisonLaunchSettings Settings::*settings;
    int quarterTurns;
};

constexpr std::array<LaunchKind, 3> kKinds{{
    {&Settings::prisonTable, 2},
    {&Settings::prisonBleachers, 1},
    {&Settings::prisonBenchPress, 2},
}};

void SpinFor(const Launch& launch, int milliseconds) {
    const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(milliseconds);
    while (std::chrono::steady_clock::now() < end) {
        actions::Spin(launch.spinPixels, launch.fps);
    }
}

void Perform(const Launch& launch) {
    input::Hold(kJumpKey);
    input::Hold(kCrouchKey);
    Wait(launch.timing.freezeDelayMs);
    {
        const FrozenScope frozen(launch.targets);
        input::Release(kCrouchKey);
        SpinFor(launch, launch.timing.freezeMs);
    }
    SpinFor(launch, launch.timing.glitchMs);
    input::MoveMouse(launch.turnPixels, 0);
    Wait(kReleaseDelayMs);
    input::Release(kJumpKey);
}

class PrisonLaunches final : public Macro {
public:
    void Tick(MacroContext& context) override {
        for (std::size_t index = 0; index < kKinds.size(); ++index) {
            const PrisonLaunchSettings& settings = (*context.settings).*(kKinds[index].settings);
            if (edges_[index].Rising(context.IsPressed(settings.trigger)) && busy_.TryAcquire()) {
                Start(context, settings, kKinds[index].quarterTurns);
            }
        }
    }

private:
    void Start(MacroContext& context, const PrisonLaunchSettings& settings, int quarterTurns) {
        const GlobalSettings& global = context.settings->global;
        const Launch launch{settings, context.roblox.CurrentTargets(*context.settings),
            camera::SpeedglitchPixels(global.sensitivity, global.camFix),
            camera::QuarterTurnPixels(global.sensitivity, global.camFix) * quarterTurns, global.fps};
        context.workers.Run(busy_.Guard([launch] { Perform(launch); }));
    }

    std::array<Edge, kKinds.size()> edges_;
    BusyFlag busy_;
};

}

MacroPtr MakePrisonLaunches() {
    return std::make_unique<PrisonLaunches>();
}

}