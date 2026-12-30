#include "macros/catalog.hpp"

namespace etu {

std::vector<MacroPtr> MakeAllMacros(LagSwitch& lagSwitch, std::atomic<bool>& adminNeeded) {
    std::vector<MacroPtr> macros;
    macros.push_back(MakeFreeze());
    macros.push_back(MakeItemDesync());
    macros.push_back(MakePressKey());
    macros.push_back(MakeWallhop());
    macros.push_back(MakeWallessLhj());
    macros.push_back(MakeSpeedglitch());
    macros.push_back(MakeHighJump());
    macros.push_back(MakeItemUnequip());
    macros.push_back(MakeItemClip());
    macros.push_back(MakeLaughClip());
    macros.push_back(MakeWallWalk());
    macros.push_back(MakeSpamKey());
    macros.push_back(MakeLedgeBounce());
    macros.push_back(MakeBunnyhop());
    macros.push_back(MakeFloorBounce());
    macros.push_back(MakePrisonWindow());
    macros.push_back(MakePrisonLaunches());
    macros.push_back(MakeLagSwitch(lagSwitch, adminNeeded));
    return macros;
}

}