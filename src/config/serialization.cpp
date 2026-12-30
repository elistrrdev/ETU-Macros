#include "config/serialization.hpp"

#include <charconv>

namespace etu {

namespace {

template <class T, class U>
concept Same = std::is_same_v<std::remove_const_t<T>, U>;

template <Same<Trigger> T, class V>
void Fields(T& s, V& v) {
    v("key", s.key);
    v("enabled", s.enabled);
}

template <Same<GlobalSettings> T, class V>
void Fields(T& s, V& v) {
    v("macros_enabled", s.macrosEnabled);
    v("roblox_only", s.robloxOnly);
    v("process_name", s.processName);
    v("sensitivity", s.sensitivity);
    v("fps", s.fps);
    v("cam_fix", s.camFix);
    v("display_scale", s.displayScale);
    v("shiftlock_key", s.shiftLockKey);
    v("force_slash_chat", s.forceSlashChat);
    v("chat_key", s.chatKey);
    v("pause_while_typing", s.pauseWhileTyping);
    v("unicode_typing", s.unicodeTyping);
    v("typing_delay_ms", s.typingDelayMs);
    v("zoom_instead_of_shiftlock", s.zoomInsteadOfShift);
    v("zoom_reverse", s.zoomReverse);
    v("always_on_top", s.alwaysOnTop);
    v("opacity", s.opacity);
}

template <Same<AntiAfkSettings> T, class V>
void Fields(T& s, V& v) {
    v("enabled", s.enabled);
    v("key", s.key);
    v("minutes", s.minutes);
    v("double_press", s.doublePress);
}

template <Same<FreezeSettings> T, class V>
void Fields(T& s, V& v) {
    v("trigger", s.trigger);
    v("max_seconds", s.maxSeconds);
    v("unfreeze_ms", s.unfreezeMs);
    v("toggle", s.toggle);
    v("all_processes", s.allProcesses);
}

template <Same<ItemDesyncSettings> T, class V>
void Fields(T& s, V& v) {
    v("trigger", s.trigger);
    v("slot", s.slot);
}

template <Same<HighJumpSettings> T, class V>
void Fields(T& s, V& v) {
    v("trigger", s.trigger);
    v("auto_inputs", s.autoInputs);
    v("fast", s.fast);
    v("flick_ms", s.flickMs);
    v("custom_freeze", s.customFreeze);
    v("freeze_ms", s.freezeMs);
    v("shift_delay_ms", s.shiftDelayMs);
    v("spin_delay_ms", s.spinDelayMs);
    v("shift_hold_ms", s.shiftHoldMs);
    v("first_key", s.firstKey);
    v("first_key_ms", s.firstKeyMs);
    v("second_key", s.secondKey);
    v("second_key_ms", s.secondKeyMs);
}

template <Same<SpeedglitchSettings> T, class V>
void Fields(T& s, V& v) {
    v("trigger", s.trigger);
    v("pixels", s.pixels);
    v("hold", s.hold);
}

template <Same<ItemUnequipSettings> T, class V>
void Fields(T& s, V& v) {
    v("trigger", s.trigger);
    v("slot", s.slot);
    v("message", s.message);
    v("emote", s.emote);
    v("send_key", s.sendKey);
    v("keep_equipped", s.keepEquipped);
}

template <Same<PressKeySettings> T, class V>
void Fields(T& s, V& v) {
    v("trigger", s.trigger);
    v("output", s.output);
    v("hold_ms", s.holdMs);
    v("delay_ms", s.delayMs);
}

template <Same<WallhopSettings> T, class V>
void Fields(T& s, V& v) {
    v("trigger", s.trigger);
    v("degrees", s.degrees);
    v("pixels", s.pixels);
    v("vertical", s.vertical);
    v("length_ms", s.lengthMs);
    v("bonus_delay_ms", s.bonusDelayMs);
    v("left", s.left);
    v("jump", s.jump);
    v("flick_back", s.flickBack);
    v("jump_key", s.jumpKey);
}

template <Same<WallessLhjSettings> T, class V>
void Fields(T& s, V& v) {
    v("trigger", s.trigger);
    v("left", s.left);
}

template <Same<ItemClipSettings> T, class V>
void Fields(T& s, V& v) {
    v("trigger", s.trigger);
    v("slot", s.slot);
    v("delay_ms", s.delayMs);
    v("hold", s.hold);
}

template <Same<LaughClipSettings> T, class V>
void Fields(T& s, V& v) {
    v("trigger", s.trigger);
    v("skip_back_key", s.skipBackKey);
}

template <Same<WallWalkSettings> T, class V>
void Fields(T& s, V& v) {
    v("trigger", s.trigger);
    v("pixels", s.pixels);
    v("left", s.left);
    v("delay_us", s.delayUs);
    v("hold", s.hold);
}

template <Same<SpamKeySettings> T, class V>
void Fields(T& s, V& v) {
    v("trigger", s.trigger);
    v("output", s.output);
    v("delay_ms", s.delayMs);
    v("hold", s.hold);
}

template <Same<LedgeBounceSettings> T, class V>
void Fields(T& s, V& v) {
    v("trigger", s.trigger);
    v("left", s.left);
    v("stay_horizontal", s.stayHorizontal);
    v("auto_hold", s.autoHold);
}

template <Same<BunnyhopSettings> T, class V>
void Fields(T& s, V& v) {
    v("trigger", s.trigger);
    v("delay_ms", s.delayMs);
    v("smart", s.smart);
}

template <Same<FloorBounceSettings> T, class V>
void Fields(T& s, V& v) {
    v("trigger", s.trigger);
    v("high_jump", s.highJump);
    v("shift_delay_ms", s.shiftDelayMs);
    v("spin_delay_ms", s.spinDelayMs);
    v("spin_ms", s.spinMs);
}

template <Same<LagSwitchSettings> T, class V>
void Fields(T& s, V& v) {
    v("trigger", s.trigger);
    v("toggle", s.toggle);
    v("prevent_disconnect", s.preventDisconnect);
    v("roblox_traffic", s.robloxTraffic);
    v("block_tcp", s.blockTcp);
    v("auto_unlag", s.autoUnlag);
    v("max_seconds", s.maxSeconds);
    v("unlag_ms", s.unlagMs);
    v("block_outbound", s.blockOutbound);
    v("block_inbound", s.blockInbound);
    v("fake_lag", s.fakeLag);
    v("fake_lag_ms", s.fakeLagMs);
    v("lag_inbound", s.lagInbound);
    v("lag_outbound", s.lagOutbound);
    v("own_driver", s.ownDriver);
    v("overlay", s.overlay);
    v("overlay_hide_inactive", s.overlayHideInactive);
    v("overlay_x", s.overlayX);
    v("overlay_y", s.overlayY);
    v("overlay_size", s.overlaySize);
    v("overlay_background", s.overlayBackground);
    v("overlay_color", s.overlayColor);
}

template <Same<PrisonWindowSettings> T, class V>
void Fields(T& s, V& v) {
    v("trigger", s.trigger);
    v("jump_key", s.jumpKey);
}

template <Same<PrisonLaunchSettings> T, class V>
void Fields(T& s, V& v) {
    v("trigger", s.trigger);
    v("freeze_delay_ms", s.freezeDelayMs);
    v("freeze_ms", s.freezeMs);
    v("glitch_ms", s.glitchMs);
}

template <Same<Settings> T, class V>
void Fields(T& s, V& v) {
    v("global", s.global);
    v("anti_afk", s.antiAfk);
    v("freeze", s.freeze);
    v("item_desync", s.itemDesync);
    v("high_jump", s.highJump);
    v("speedglitch", s.speedglitch);
    v("item_unequip", s.itemUnequip);
    v("press_key", s.pressKeys);
    v("wallhop", s.wallhops);
    v("walless_lhj", s.wallessLhj);
    v("item_clip", s.itemClip);
    v("laugh_clip", s.laughClip);
    v("wall_walk", s.wallWalk);
    v("spam_key", s.spamKeys);
    v("ledge_bounce", s.ledgeBounce);
    v("bunnyhop", s.bunnyhop);
    v("floor_bounce", s.floorBounce);
    v("lag_switch", s.lagSwitch);
    v("pl_prison_cell_window", s.prisonWindow);
    v("pl_table", s.prisonTable);
    v("pl_bleachers", s.prisonBleachers);
    v("pl_bench_press", s.prisonBenchPress);
    v("order", s.order);
}

template <Same<Palette> T, class V>
void Fields(T& s, V& v) {
    v("background", s.background);
    v("panel", s.panel);
    v("field", s.field);
    v("button", s.button);
    v("accent", s.accent);
    v("text", s.text);
    v("text_muted", s.textMuted);
    v("border", s.border);
    v("success", s.success);
    v("warning", s.warning);
    v("error", s.error);
}

template <Same<Design> T, class V>
void Fields(T& s, V& v) {
    v("colors", s.colors);
    v("border", s.border);
    v("rounding", s.rounding);
    v("spacing", s.spacing);
    v("text_size", s.textSize);
}

template <Same<WindowPlacement> T, class V>
void Fields(T& s, V& v) {
    v("x", s.x);
    v("y", s.y);
    v("width", s.width);
    v("height", s.height);
}

template <Same<Preferences> T, class V>
void Fields(T& s, V& v) {
    v("design", s.design);
    v("window", s.window);
    v("skip_admin_popup", s.skipAdminPopup);
    v("search_updates", s.searchUpdates);
}

template <class T>
Json Encode(const T& value);

struct Writer {
    Json::Object members;

    template <class T>
    void operator()(const char* name, const T& value) {
        members.emplace_back(name, Encode(value));
    }
};

template <class T>
Json EncodeList(const T& values) {
    Json::Array items;
    for (const auto& value : values) {
        items.push_back(Encode(value));
    }
    return Json(std::move(items));
}

double ShortestDecimal(float value) {
    char buffer[64]{};
    const char* end = std::to_chars(buffer, buffer + sizeof(buffer), value).ptr;
    double number = 0.0;
    std::from_chars(buffer, end, number);
    return number;
}

template <class T>
Json Encode(const T& value) {
    if constexpr (std::is_same_v<T, float>) {
        return Json(ShortestDecimal(value));
    } else if constexpr (std::is_arithmetic_v<T> || std::is_same_v<T, std::string>) {
        return Json(value);
    } else if constexpr (requires { value.begin(); }) {
        return EncodeList(value);
    } else {
        Writer writer;
        Fields(value, writer);
        return Json(std::move(writer.members));
    }
}

template <class T>
    requires std::is_arithmetic_v<T>
void Decode(const Json& json, T& value);

template <class T>
    requires std::is_class_v<T>
void Decode(const Json& json, T& value);

template <class T>
void Decode(const Json& json, std::vector<T>& values);

template <class T, std::size_t Size>
void Decode(const Json& json, std::array<T, Size>& values);

void Decode(const Json& json, bool& value) {
    if (const bool* boolean = json.AsBool()) {
        value = *boolean;
    }
}

void Decode(const Json& json, std::string& value) {
    if (const std::string* text = json.AsString()) {
        value = *text;
    }
}

template <class T>
    requires std::is_arithmetic_v<T>
void Decode(const Json& json, T& value) {
    if (const double* number = json.AsNumber()) {
        const double low = static_cast<double>(std::numeric_limits<T>::lowest());
        const double high = static_cast<double>(std::numeric_limits<T>::max());
        value = static_cast<T>(std::clamp(*number, low, high));
    }
}

template <class T>
void Decode(const Json& json, std::vector<T>& values) {
    if (const Json::Array* items = json.AsArray()) {
        values.clear();
        for (const Json& item : *items) {
            Decode(item, values.emplace_back());
        }
    }
}

template <class T, std::size_t Size>
void Decode(const Json& json, std::array<T, Size>& values) {
    const Json::Array* items = json.AsArray();
    if (!items || items->size() != Size) {
        return;
    }
    for (std::size_t index = 0; index < Size; ++index) {
        Decode((*items)[index], values[index]);
    }
}

struct Reader {
    const Json& json;

    template <class T>
    void operator()(const char* name, T& value) {
        if (const Json* member = json.Find(name)) {
            Decode(*member, value);
        }
    }
};

template <class T>
    requires std::is_class_v<T>
void Decode(const Json& json, T& value) {
    Reader reader{json};
    Fields(value, reader);
}

}

Json ToJson(const Settings& settings) {
    return Encode(settings);
}

Json ToJson(const Preferences& preferences) {
    return Encode(preferences);
}

Settings SettingsFromJson(const Json& json) {
    Settings settings;
    Decode(json, settings);
    Sanitize(settings);
    return settings;
}

Preferences PreferencesFromJson(const Json& json) {
    Preferences preferences;
    Decode(json, preferences);
    preferences.design.Sanitize();
    return preferences;
}

}