#include "core/settings.hpp"

#include "core/camera_math.hpp"

namespace etu {

namespace {

constexpr int kMaxDelayMs = 60000;
constexpr int kMaxPixels = 1000000;
constexpr std::size_t kMaxInstances = 64;

void ClampDelay(int& value) {
    value = std::clamp(value, 0, kMaxDelayMs);
}

void ClampSlot(int& value) {
    value = std::clamp(value, 0, 9);
}

void ClampPixels(int& value) {
    value = std::clamp(value, -kMaxPixels, kMaxPixels);
}

void ClampFinite(double& value, double low, double high, double fallback) {
    value = std::isfinite(value) ? std::clamp(value, low, high) : fallback;
}

void ClampFinite(float& value, float low, float high, float fallback) {
    value = std::isfinite(value) ? std::clamp(value, low, high) : fallback;
}

template <class T>
void RepairInstances(std::vector<T>& instances) {
    if (instances.empty()) {
        instances.emplace_back();
    }
    if (instances.size() > kMaxInstances) {
        instances.resize(kMaxInstances);
    }
}

template <class T>
void EraseInstance(std::vector<T>& instances, int instance) {
    if (instances.size() > 1 && instance >= 0 && instance < static_cast<int>(instances.size())) {
        instances.erase(instances.begin() + instance);
    }
}

template <class T>
void AppendInstance(std::vector<T>& instances) {
    if (instances.size() < kMaxInstances) {
        instances.emplace_back();
    }
}

template <class T>
T& InstanceAt(std::vector<T>& instances, int instance) {
    const int last = static_cast<int>(instances.size()) - 1;
    return instances[static_cast<std::size_t>(std::clamp(instance, 0, last))];
}

void RepairOrder(std::array<int, kMacroCount>& order) {
    std::array<bool, kMacroCount> used{};
    for (const int id : order) {
        if (id < 0 || id >= kMacroCount || used[static_cast<std::size_t>(id)]) {
            order = DefaultMacroOrder();
            return;
        }
        used[static_cast<std::size_t>(id)] = true;
    }
}

void SanitizeLaunch(PrisonLaunchSettings& launch) {
    launch.freezeDelayMs = std::clamp(launch.freezeDelayMs, 0, 1000);
    launch.freezeMs = std::clamp(launch.freezeMs, 0, 9000);
    launch.glitchMs = std::clamp(launch.glitchMs, 0, 5000);
}

}

std::array<int, kMacroCount> DefaultMacroOrder() {
    return {0, 1, 2, 15, 3, 4, 5, 6, 13, 7, 8, 9, 10, 11, 12, 14, 16, 17, 18, 19};
}

Trigger& TriggerOf(Settings& settings, MacroId id, int instance) {
    switch (id) {
    case MacroId::Freeze: return settings.freeze.trigger;
    case MacroId::ItemDesync: return settings.itemDesync.trigger;
    case MacroId::HighJump: return settings.highJump.trigger;
    case MacroId::Speedglitch: return settings.speedglitch.trigger;
    case MacroId::ItemUnequip: return settings.itemUnequip.trigger;
    case MacroId::PressKey: return InstanceAt(settings.pressKeys, instance).trigger;
    case MacroId::Wallhop: return InstanceAt(settings.wallhops, instance).trigger;
    case MacroId::WallessLhj: return settings.wallessLhj.trigger;
    case MacroId::ItemClip: return settings.itemClip.trigger;
    case MacroId::LaughClip: return settings.laughClip.trigger;
    case MacroId::WallWalk: return settings.wallWalk.trigger;
    case MacroId::SpamKey: return InstanceAt(settings.spamKeys, instance).trigger;
    case MacroId::LedgeBounce: return settings.ledgeBounce.trigger;
    case MacroId::Bunnyhop: return settings.bunnyhop.trigger;
    case MacroId::FloorBounce: return settings.floorBounce.trigger;
    case MacroId::LagSwitch: return settings.lagSwitch.trigger;
    case MacroId::PrisonWindow: return settings.prisonWindow.trigger;
    case MacroId::PrisonTable: return settings.prisonTable.trigger;
    case MacroId::PrisonBleachers: return settings.prisonBleachers.trigger;
    case MacroId::PrisonBenchPress: return settings.prisonBenchPress.trigger;
    case MacroId::Count: break;
    }
    return settings.freeze.trigger;
}

Hotkey DefaultKey(MacroId id) {
    Settings defaults;
    return TriggerOf(defaults, id).key;
}

bool HasInstances(MacroId id) {
    return id == MacroId::PressKey || id == MacroId::Wallhop || id == MacroId::SpamKey;
}

int InstanceCount(const Settings& settings, MacroId id) {
    switch (id) {
    case MacroId::PressKey: return static_cast<int>(settings.pressKeys.size());
    case MacroId::Wallhop: return static_cast<int>(settings.wallhops.size());
    case MacroId::SpamKey: return static_cast<int>(settings.spamKeys.size());
    default: return 1;
    }
}

void AddInstance(Settings& settings, MacroId id) {
    switch (id) {
    case MacroId::PressKey: AppendInstance(settings.pressKeys); break;
    case MacroId::Wallhop:
        AppendInstance(settings.wallhops);
        ResetMacro(settings, id, static_cast<int>(settings.wallhops.size()) - 1);
        break;
    case MacroId::SpamKey: AppendInstance(settings.spamKeys); break;
    default: break;
    }
}

void RemoveInstance(Settings& settings, MacroId id, int instance) {
    switch (id) {
    case MacroId::PressKey: EraseInstance(settings.pressKeys, instance); break;
    case MacroId::Wallhop: EraseInstance(settings.wallhops, instance); break;
    case MacroId::SpamKey: EraseInstance(settings.spamKeys, instance); break;
    default: break;
    }
}

void ResetMacro(Settings& settings, MacroId id, int instance) {
    const Settings defaults;
    const GlobalSettings& global = settings.global;
    switch (id) {
    case MacroId::Freeze: settings.freeze = defaults.freeze; break;
    case MacroId::ItemDesync: settings.itemDesync = defaults.itemDesync; break;
    case MacroId::HighJump: settings.highJump = defaults.highJump; break;
    case MacroId::Speedglitch:
        settings.speedglitch = defaults.speedglitch;
        settings.speedglitch.pixels = camera::SpeedglitchPixels(global.sensitivity, global.camFix);
        break;
    case MacroId::ItemUnequip: settings.itemUnequip = defaults.itemUnequip; break;
    case MacroId::PressKey: InstanceAt(settings.pressKeys, instance) = PressKeySettings{}; break;
    case MacroId::Wallhop: {
        WallhopSettings& wallhop = InstanceAt(settings.wallhops, instance);
        wallhop = WallhopSettings{};
        wallhop.pixels = camera::FlickPixels(wallhop.degrees, global.sensitivity, global.camFix);
        break;
    }
    case MacroId::WallessLhj: settings.wallessLhj = defaults.wallessLhj; break;
    case MacroId::ItemClip: settings.itemClip = defaults.itemClip; break;
    case MacroId::LaughClip: settings.laughClip = defaults.laughClip; break;
    case MacroId::WallWalk:
        settings.wallWalk = defaults.wallWalk;
        settings.wallWalk.pixels = camera::WallWalkPixels(global.sensitivity, global.camFix);
        break;
    case MacroId::SpamKey: InstanceAt(settings.spamKeys, instance) = SpamKeySettings{}; break;
    case MacroId::LedgeBounce: settings.ledgeBounce = defaults.ledgeBounce; break;
    case MacroId::Bunnyhop: settings.bunnyhop = defaults.bunnyhop; break;
    case MacroId::FloorBounce: settings.floorBounce = defaults.floorBounce; break;
    case MacroId::LagSwitch: settings.lagSwitch = defaults.lagSwitch; break;
    case MacroId::PrisonWindow: settings.prisonWindow = defaults.prisonWindow; break;
    case MacroId::PrisonTable: settings.prisonTable = defaults.prisonTable; break;
    case MacroId::PrisonBleachers: settings.prisonBleachers = defaults.prisonBleachers; break;
    case MacroId::PrisonBenchPress: settings.prisonBenchPress = defaults.prisonBenchPress; break;
    case MacroId::Count: break;
    }
}

void ApplySensitivity(Settings& settings) {
    const GlobalSettings& global = settings.global;
    if (global.sensitivity <= 0.0) {
        return;
    }
    for (WallhopSettings& wallhop : settings.wallhops) {
        wallhop.pixels = camera::FlickPixels(wallhop.degrees, global.sensitivity, global.camFix);
    }
    settings.speedglitch.pixels = camera::SpeedglitchPixels(global.sensitivity, global.camFix);
    settings.wallWalk.pixels = camera::WallWalkPixels(global.sensitivity, global.camFix);
}

void ApplyCamFix(Settings& settings) {
    const GlobalSettings& global = settings.global;
    if (global.sensitivity <= 0.0) {
        return;
    }
    for (WallhopSettings& wallhop : settings.wallhops) {
        wallhop.degrees = camera::FlickDegrees(wallhop.pixels, global.sensitivity, global.camFix);
    }
    settings.speedglitch.pixels = camera::SpeedglitchPixels(global.sensitivity, global.camFix);
    settings.wallWalk.pixels = camera::WallWalkPixels(global.sensitivity, global.camFix);
}

void Sanitize(Settings& settings) {
    GlobalSettings& global = settings.global;
    ClampFinite(global.sensitivity, 0.0, 100.0, 0.5);
    ClampFinite(global.opacity, 20.0f, 100.0f, 100.0f);
    global.fps = std::clamp(global.fps, 1, 10000);
    global.displayScale = std::clamp(global.displayScale, 10, 500);
    ClampDelay(global.typingDelayMs);
    settings.antiAfk.minutes = std::clamp(settings.antiAfk.minutes, 1, 1440);

    ClampFinite(settings.freeze.maxSeconds, 0.0f, 9.8f, 9.0f);
    ClampDelay(settings.freeze.unfreezeMs);
    ClampSlot(settings.itemDesync.slot);

    HighJumpSettings& highJump = settings.highJump;
    ClampDelay(highJump.flickMs);
    ClampDelay(highJump.freezeMs);
    ClampDelay(highJump.shiftDelayMs);
    ClampDelay(highJump.spinDelayMs);
    ClampDelay(highJump.shiftHoldMs);
    ClampDelay(highJump.firstKeyMs);
    ClampDelay(highJump.secondKeyMs);

    ClampPixels(settings.speedglitch.pixels);
    ClampSlot(settings.itemUnequip.slot);
    settings.itemUnequip.emote = std::clamp(settings.itemUnequip.emote, 0, 2);

    RepairInstances(settings.pressKeys);
    for (PressKeySettings& pressKey : settings.pressKeys) {
        ClampDelay(pressKey.holdMs);
        ClampDelay(pressKey.delayMs);
    }

    RepairInstances(settings.wallhops);
    for (WallhopSettings& wallhop : settings.wallhops) {
        ClampFinite(wallhop.degrees, -1000000.0, 1000000.0, 75.0);
        ClampPixels(wallhop.pixels);
        ClampPixels(wallhop.vertical);
        ClampDelay(wallhop.lengthMs);
        ClampDelay(wallhop.bonusDelayMs);
    }

    ClampSlot(settings.itemClip.slot);
    ClampDelay(settings.itemClip.delayMs);
    ClampPixels(settings.wallWalk.pixels);
    settings.wallWalk.delayUs = std::clamp(settings.wallWalk.delayUs, 0, 10000000);

    RepairInstances(settings.spamKeys);
    for (SpamKeySettings& spamKey : settings.spamKeys) {
        ClampFinite(spamKey.delayMs, 0.0, static_cast<double>(kMaxDelayMs), 20.0);
    }

    ClampDelay(settings.bunnyhop.delayMs);
    ClampDelay(settings.floorBounce.shiftDelayMs);
    ClampDelay(settings.floorBounce.spinDelayMs);
    ClampDelay(settings.floorBounce.spinMs);

    LagSwitchSettings& lagSwitch = settings.lagSwitch;
    ClampFinite(lagSwitch.maxSeconds, 0.0f, 15.0f, 9.0f);
    ClampDelay(lagSwitch.unlagMs);
    ClampDelay(lagSwitch.fakeLagMs);
    lagSwitch.overlaySize = std::clamp(lagSwitch.overlaySize, 10, 100);
    for (float& channel : lagSwitch.overlayColor) {
        ClampFinite(channel, 0.0f, 1.0f, 0.0f);
    }

    SanitizeLaunch(settings.prisonTable);
    SanitizeLaunch(settings.prisonBleachers);
    SanitizeLaunch(settings.prisonBenchPress);
    RepairOrder(settings.order);
}

}