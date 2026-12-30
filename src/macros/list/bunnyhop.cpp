#include "macros/catalog.hpp"

#include "macros/repeat_loop.hpp"

namespace etu {

namespace {

class Bunnyhop final : public Macro {
public:
    void Tick(MacroContext& context) override {
        const BunnyhopSettings& settings = context.settings->bunnyhop;
        const Hotkey key = settings.trigger.key;
        context.hooks.WatchKey(MainKey(key));
        if (!settings.trigger.enabled || !context.roblox.Allows(context.settings->global)) {
            loop_.Stop();
            return;
        }
        UpdateChat(context);
        if (IsHeld(context, key) && !(settings.smart && chatOpen_)) {
            loop_.Run(context.workers, {key, std::max(settings.delayMs / 2, 1)});
        } else {
            loop_.Stop();
        }
    }

    void Pause() override { loop_.Stop(); }

private:
    void UpdateChat(MacroContext& context) {
        if (context.hotkeys.IsPressed(context.settings->global.chatKey)) {
            chatOpen_ = true;
        } else if (context.hotkeys.IsPressed(VK_RETURN) || context.hotkeys.IsPressed(VK_LBUTTON)) {
            chatOpen_ = false;
        }
    }

    static bool IsHeld(MacroContext& context, Hotkey key) {
        if (MainKey(key) == keys::kNone || IsWheel(key) || context.typing.Blocks(key)) {
            return false;
        }
        if (!context.hotkeys.ModifiersPressed(key)) {
            return false;
        }
        return IsMouseButton(key) ? context.hotkeys.IsPressed(key) : context.hooks.IsWatchedKeyHeld();
    }

    bool chatOpen_ = false;
    RepeatLoop loop_{RepeatLoop::Ending::AfterTap};
};

}

MacroPtr MakeBunnyhop() {
    return std::make_unique<Bunnyhop>();
}

}