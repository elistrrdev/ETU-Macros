#pragma once

#include "core/hotkey.hpp"

namespace etu {

enum class MacroId {
    Freeze,
    ItemDesync,
    HighJump,
    Speedglitch,
    ItemUnequip,
    PressKey,
    Wallhop,
    WallessLhj,
    ItemClip,
    LaughClip,
    WallWalk,
    SpamKey,
    LedgeBounce,
    Bunnyhop,
    FloorBounce,
    LagSwitch,
    PrisonWindow,
    PrisonTable,
    PrisonBleachers,
    PrisonBenchPress,
    Count
};

inline constexpr int kMacroCount = static_cast<int>(MacroId::Count);

struct Trigger {
    Hotkey key = keys::kNone;
    bool enabled = false;

    bool operator==(const Trigger&) const = default;
};

struct AntiAfkSettings {
    bool enabled = true;
    Hotkey key = VK_OEM_5;
    int minutes = 15;
    bool doublePress = true;

    bool operator==(const AntiAfkSettings&) const = default;
};

struct GlobalSettings {
    bool macrosEnabled = true;
    bool robloxOnly = true;
    std::string processName = "RobloxPlayerBeta.exe";
    double sensitivity = 0.5;
    int fps = 60;
    bool camFix = false;
    int displayScale = 100;
    Hotkey shiftLockKey = VK_SHIFT;
    bool forceSlashChat = true;
    Hotkey chatKey = VK_OEM_2;
    bool pauseWhileTyping = true;
    bool unicodeTyping = true;
    int typingDelayMs = 1;
    bool zoomInsteadOfShift = false;
    bool zoomReverse = false;
    bool alwaysOnTop = false;
    float opacity = 100.0f;

    bool operator==(const GlobalSettings&) const = default;
};

struct FreezeSettings {
    Trigger trigger{VK_MBUTTON, true};
    float maxSeconds = 9.0f;
    int unfreezeMs = 50;
    bool toggle = false;
    bool allProcesses = false;

    bool operator==(const FreezeSettings&) const = default;
};

struct ItemDesyncSettings {
    Trigger trigger{VK_F5, false};
    int slot = 5;

    bool operator==(const ItemDesyncSettings&) const = default;
};

struct HighJumpSettings {
    Trigger trigger{VK_XBUTTON1, false};
    bool autoInputs = false;
    bool fast = false;
    int flickMs = 243;
    bool customFreeze = false;
    int freezeMs = 500;
    int shiftDelayMs = 9;
    int spinDelayMs = 17;
    int shiftHoldMs = 16;
    Hotkey firstKey = VK_SPACE;
    int firstKeyMs = 550;
    Hotkey secondKey = 'W';
    int secondKeyMs = 68;

    bool operator==(const HighJumpSettings&) const = default;
};

struct SpeedglitchSettings {
    Trigger trigger{'X', false};
    int pixels = 716;
    bool hold = false;

    bool operator==(const SpeedglitchSettings&) const = default;
};

struct ItemUnequipSettings {
    Trigger trigger{VK_F8, false};
    int slot = 3;
    std::string message;
    int emote = 0;
    Hotkey sendKey = VK_RETURN;
    bool keepEquipped = false;

    bool operator==(const ItemUnequipSettings&) const = default;
};

struct PressKeySettings {
    Trigger trigger{'Z', false};
    Hotkey output = 'D';
    int holdMs = 16;
    int delayMs = 0;

    bool operator==(const PressKeySettings&) const = default;
};

struct WallhopSettings {
    Trigger trigger{VK_XBUTTON2, false};
    double degrees = 75.0;
    int pixels = 300;
    int vertical = 0;
    int lengthMs = 19;
    int bonusDelayMs = 0;
    bool left = false;
    bool jump = true;
    bool flickBack = true;
    Hotkey jumpKey = VK_SPACE;

    bool operator==(const WallhopSettings&) const = default;
};

struct WallessLhjSettings {
    Trigger trigger{VK_F6, false};
    bool left = false;

    bool operator==(const WallessLhjSettings&) const = default;
};

struct ItemClipSettings {
    Trigger trigger{VK_F3, false};
    int slot = 7;
    int delayMs = 34;
    bool hold = false;

    bool operator==(const ItemClipSettings&) const = default;
};

struct LaughClipSettings {
    Trigger trigger{VK_F7, false};
    bool skipBackKey = false;

    bool operator==(const LaughClipSettings&) const = default;
};

struct WallWalkSettings {
    Trigger trigger{VK_F1, false};
    int pixels = 94;
    bool left = false;
    int delayUs = 72720;
    bool hold = false;

    bool operator==(const WallWalkSettings&) const = default;
};

struct SpamKeySettings {
    Trigger trigger{VK_OEM_4, false};
    Hotkey output = VK_LBUTTON;
    double delayMs = 20.0;
    bool hold = false;

    bool operator==(const SpamKeySettings&) const = default;
};

struct LedgeBounceSettings {
    Trigger trigger{'C', false};
    bool left = false;
    bool stayHorizontal = true;
    bool autoHold = true;

    bool operator==(const LedgeBounceSettings&) const = default;
};

struct BunnyhopSettings {
    Trigger trigger{VK_SPACE, false};
    int delayMs = 10;
    bool smart = true;

    bool operator==(const BunnyhopSettings&) const = default;
};

struct FloorBounceSettings {
    Trigger trigger{VK_F4, false};
    bool highJump = false;
    int shiftDelayMs = 5;
    int spinDelayMs = 8;
    int spinMs = 100;

    bool operator==(const FloorBounceSettings&) const = default;
};

struct LagSwitchSettings {
    Trigger trigger{VK_OEM_PLUS, false};
    bool toggle = true;
    bool preventDisconnect = true;
    bool robloxTraffic = true;
    bool blockTcp = false;
    bool autoUnlag = false;
    float maxSeconds = 9.0f;
    int unlagMs = 50;
    bool blockOutbound = true;
    bool blockInbound = true;
    bool fakeLag = false;
    int fakeLagMs = 0;
    bool lagInbound = true;
    bool lagOutbound = true;
    bool ownDriver = false;
    bool overlay = false;
    bool overlayHideInactive = false;
    int overlayX = -1;
    int overlayY = 50;
    int overlaySize = 20;
    bool overlayBackground = false;
    std::array<float, 3> overlayColor{60.0f / 255.0f, 90.0f / 255.0f, 160.0f / 255.0f};

    bool operator==(const LagSwitchSettings&) const = default;
};

struct PrisonWindowSettings {
    Trigger trigger{'Y', false};
    Hotkey jumpKey = VK_SPACE;

    bool operator==(const PrisonWindowSettings&) const = default;
};

struct PrisonLaunchSettings {
    Trigger trigger{};
    int freezeDelayMs = 30;
    int freezeMs = 500;
    int glitchMs = 200;

    bool operator==(const PrisonLaunchSettings&) const = default;
};

std::array<int, kMacroCount> DefaultMacroOrder();

struct Settings {
    GlobalSettings global;
    AntiAfkSettings antiAfk;
    FreezeSettings freeze;
    ItemDesyncSettings itemDesync;
    HighJumpSettings highJump;
    SpeedglitchSettings speedglitch;
    ItemUnequipSettings itemUnequip;
    std::vector<PressKeySettings> pressKeys{PressKeySettings{}};
    std::vector<WallhopSettings> wallhops{WallhopSettings{}};
    WallessLhjSettings wallessLhj;
    ItemClipSettings itemClip;
    LaughClipSettings laughClip;
    WallWalkSettings wallWalk;
    std::vector<SpamKeySettings> spamKeys{SpamKeySettings{}};
    LedgeBounceSettings ledgeBounce;
    BunnyhopSettings bunnyhop;
    FloorBounceSettings floorBounce;
    LagSwitchSettings lagSwitch;
    PrisonWindowSettings prisonWindow;
    PrisonLaunchSettings prisonTable{Trigger{'U', false}};
    PrisonLaunchSettings prisonBleachers{Trigger{'J', false}};
    PrisonLaunchSettings prisonBenchPress{Trigger{'K', false}};
    std::array<int, kMacroCount> order = DefaultMacroOrder();

    bool operator==(const Settings&) const = default;
};

Trigger& TriggerOf(Settings& settings, MacroId id, int instance = 0);
Hotkey DefaultKey(MacroId id);
bool HasInstances(MacroId id);
int InstanceCount(const Settings& settings, MacroId id);
void AddInstance(Settings& settings, MacroId id);
void RemoveInstance(Settings& settings, MacroId id, int instance);
void ResetMacro(Settings& settings, MacroId id, int instance);
void ApplySensitivity(Settings& settings);
void ApplyCamFix(Settings& settings);
void Sanitize(Settings& settings);

}