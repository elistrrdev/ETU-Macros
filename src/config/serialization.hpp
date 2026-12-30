#pragma once

#include "config/json.hpp"
#include "config/preferences.hpp"
#include "core/settings.hpp"

namespace etu {

Json ToJson(const Settings& settings);
Json ToJson(const Preferences& preferences);
Settings SettingsFromJson(const Json& json);
Preferences PreferencesFromJson(const Json& json);

}