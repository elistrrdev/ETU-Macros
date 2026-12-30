#include "core/macro_info.hpp"

namespace etu {

namespace {

constexpr std::array<MacroInfo, kMacroCount> kInfos{{
    {"Freeze", "Stops Roblox for a moment, for as long as you want."},
    {"Item Desync", "Makes the server see your item in another way than you do."},
    {"Wall Helicopter High Jump", "Jumps very high off a wall with a short freeze and a fast spin."},
    {"Speedglitch", "Turns you around again and again, so you fly forward very fast."},
    {"Item Unequip COM Offset", "Moves your center of mass with an emote and an item."},
    {"Press a Button", "Presses another key for you."},
    {"Wallhop/Rotation", "Turns the camera quickly and jumps, so you can hop off a wall."},
    {"Walless LHJ", "Does a high jump with lag, without any wall."},
    {"Item Clip", "Equips and unequips an item quickly to get you through thin walls."},
    {"Laugh Clip", "Uses the laugh emote to get you through a wall."},
    {"Wall-Walk", "Lets you walk along the gap between two wall parts."},
    {"Spam a Key", "Presses a key again and again, as fast as you want."},
    {"Ledge Bounce", "Falls off an edge and bounces you back up."},
    {"Smart Bunnyhop", "Keeps you hopping while you hold the key."},
    {"Floor Bounce", "Jumps much higher than normal from flat ground."},
    {"Lag Switch", "Blocks or delays your internet traffic for a moment."},
    {"Prison Cell Window", "This macro automatically flicks 178 degrees on a prison cell window to easily escape.", Category::PrisonLife},
    {"Table", "This macro will throw you onto the roof when you are positioned under the table on your right, in the outside.", Category::PrisonLife},
    {"Bleachers", "This macro will throw you high in the air so you get over the electrical fence, in the outside.", Category::PrisonLife},
    {"Bench press", "This macro will throw you high in the air so you get on the guards wall.", Category::PrisonLife},
}};

constexpr std::array<const char*, kCategoryCount> kCategoryTitles{"General", "Prison Life"};

}

const MacroInfo& InfoOf(MacroId id) {
    return kInfos[static_cast<std::size_t>(id)];
}

const char* CategoryTitle(Category category) {
    return kCategoryTitles[static_cast<std::size_t>(category)];
}

std::string InstanceTitle(MacroId id, int instance) {
    return std::string(InfoOf(id).title) + " " + std::to_string(instance + 1);
}

}