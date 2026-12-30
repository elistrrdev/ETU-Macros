#include "ui/pages/page_parts.hpp"

namespace etu::ui::pages {

void WallessLhj(UiContext& context) {
    Toggle("Jump to the left side", context.settings.wallessLhj.left);
    HowToUse({
        "This is a high jump with lag that needs no wall. You need a COM offset to the side or down.",
        "Keep one whole foot on the platform, then press the key.",
    });
}

}