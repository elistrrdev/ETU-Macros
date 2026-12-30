#include "ui/pages/page_parts.hpp"

namespace etu::ui::pages {

void LaughClip(UiContext& context) {
    Toggle("Do not press S (a little weaker, but it disturbs your own movement less)", context.settings.laughClip.skipBackKey);
    HowToUse({
        "Stand with your back to the wall, turn shiftlock on and look away from the wall. The macro types /e laugh and gets you through walls that are 1 stud thick or more.",
        "You need an R6 character and more than 60 FPS. The key that sends the message is the one from Item Unequip COM Offset.",
    });
}

}