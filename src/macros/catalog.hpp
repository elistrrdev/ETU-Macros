#pragma once

#include "macros/macro.hpp"
#include "platform/lag_switch.hpp"

namespace etu {

using MacroPtr = std::unique_ptr<Macro>;

MacroPtr MakeFreeze();
MacroPtr MakeItemDesync();
MacroPtr MakePressKey();
MacroPtr MakeWallhop();
MacroPtr MakeWallessLhj();
MacroPtr MakeSpeedglitch();
MacroPtr MakeHighJump();
MacroPtr MakeItemUnequip();
MacroPtr MakeItemClip();
MacroPtr MakeLaughClip();
MacroPtr MakeWallWalk();
MacroPtr MakeSpamKey();
MacroPtr MakeLedgeBounce();
MacroPtr MakeBunnyhop();
MacroPtr MakeFloorBounce();
MacroPtr MakeLagSwitch(LagSwitch& lagSwitch, std::atomic<bool>& adminNeeded);
MacroPtr MakePrisonWindow();
MacroPtr MakePrisonLaunches();
MacroPtr MakeAntiAfk();

std::vector<MacroPtr> MakeAllMacros(LagSwitch& lagSwitch, std::atomic<bool>& adminNeeded);

}