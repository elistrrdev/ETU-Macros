#include "ui/pages/page_parts.hpp"

namespace etu::ui::pages {

void Bunnyhop(UiContext& context) {
    BunnyhopSettings& hop = context.settings.bunnyhop;
    IntRow("Delay", hop.delayMs, BunnyhopSettings{}.delayMs);
    Toggle("Pause while the chat is open", hop.smart);
    MutedParagraph("Your chat key pauses it. Enter or a left click lets it go on.");
    HowToUse({"Hold the key to keep hopping. Let go to stop."});
}

}