#include "config/profile_store.hpp"

#include "config/serialization.hpp"

namespace etu {

namespace {

constexpr const char* kMetadata = "_metadata";
constexpr const char* kLastProfile = "last_active_profile";
constexpr const char* kPreferences = "preferences";

std::optional<std::string> ReadFile(const std::filesystem::path& file) {
    std::ifstream stream(file, std::ios::binary);
    if (!stream) {
        return std::nullopt;
    }
    return std::string(std::istreambuf_iterator<char>(stream), {});
}

bool WriteFileSafely(const std::filesystem::path& file, const std::string& text) {
    std::filesystem::path temporary = file;
    temporary += L".tmp";
    {
        std::ofstream stream(temporary, std::ios::binary | std::ios::trunc);
        stream.write(text.data(), static_cast<std::streamsize>(text.size()));
        stream.close();
        if (!stream) {
            DeleteFileW(temporary.c_str());
            return false;
        }
    }
    if (!MoveFileExW(temporary.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(temporary.c_str());
        return false;
    }
    return true;
}

void KeepBrokenFile(const std::filesystem::path& file) {
    std::filesystem::path backup = file;
    backup += L".bak";
    CopyFileW(file.c_str(), backup.c_str(), FALSE);
}

}

ProfileStore::ProfileStore(std::filesystem::path file) : file_(std::move(file)), root_(Json::Object{}) {}

Settings ProfileStore::Open() {
    if (const auto text = ReadFile(file_)) {
        auto parsed = Json::Parse(*text);
        if (parsed && parsed->AsObject()) {
            root_ = std::move(*parsed);
            written_ = *text;
        } else {
            KeepBrokenFile(file_);
            error_ = "ETUSettings.json was damaged. It was kept as ETUSettings.json.bak and new settings were created.";
        }
    }

    if (const Json* metadata = root_.Find(kMetadata)) {
        if (const Json* saved = metadata->Find(kPreferences)) {
            preferences = PreferencesFromJson(*saved);
        }
        if (const Json* last = metadata->Find(kLastProfile); last && last->AsString()) {
            active_ = *last->AsString();
        }
    }

    root_.Set(kDefaultProfile, ToJson(Settings{}));
    if (!Contains(active_)) {
        const std::vector<std::string> names = Names();
        active_ = names.size() > 1 ? names[1] : FreshName();
    }
    if (!Contains(active_)) {
        root_.Set(active_, ToJson(Settings{}));
    }
    const Settings settings = Load(active_);
    Flush();
    return settings;
}

std::vector<std::string> ProfileStore::Names() const {
    std::vector<std::string> names;
    for (const auto& [name, value] : *root_.AsObject()) {
        if (name != kMetadata && name != kDefaultProfile && value.AsObject()) {
            names.push_back(name);
        }
    }
    std::sort(names.begin(), names.end());
    names.insert(names.begin(), kDefaultProfile);
    return names;
}

bool ProfileStore::Contains(const std::string& name) const {
    const Json* profile = name == kMetadata ? nullptr : root_.Find(name);
    return profile && profile->AsObject();
}

bool ProfileStore::IsFree(const std::string& name) const {
    return name != kMetadata && !root_.Find(name);
}

Json ProfileStore::Profile(const std::string& name) const {
    const Json* profile = root_.Find(name);
    return profile ? *profile : Json(Json::Object{});
}

Settings ProfileStore::Load(const std::string& name) {
    active_ = name;
    return SettingsFromJson(Profile(name));
}

void ProfileStore::SaveAs(const std::string& name, const Settings& settings) {
    active_ = name == kDefaultProfile ? FreshName() : name;
    root_.Set(active_, ToJson(settings));
}

void ProfileStore::SaveActive(const Settings& settings) {
    if (active_ == kDefaultProfile && settings == SettingsFromJson(Profile(kDefaultProfile))) {
        return;
    }
    SaveAs(active_, settings);
}

std::string ProfileStore::Duplicate(const std::string& name) {
    std::string copy = name + " (Copy)";
    if (name == kDefaultProfile) {
        copy = FreshName();
    }
    for (int number = 2; Contains(copy); ++number) {
        copy = name + " (Copy " + std::to_string(number) + ")";
    }
    root_.Set(copy, Profile(name));
    listChanged_ = true;
    return copy;
}

void ProfileStore::Rename(const std::string& from, const std::string& to) {
    if (from == kDefaultProfile || !Contains(from) || !IsFree(to)) {
        return;
    }
    root_.Set(to, Profile(from));
    root_.Erase(from);
    listChanged_ = true;
    if (active_ == from) {
        active_ = to;
    }
}

void ProfileStore::Remove(const std::string& name) {
    if (name != kDefaultProfile && name != kMetadata) {
        root_.Erase(name);
        listChanged_ = true;
    }
}

std::string ProfileStore::FreshName() const {
    int number = 1;
    while (Contains("Profile " + std::to_string(number))) {
        ++number;
    }
    return "Profile " + std::to_string(number);
}

bool ProfileStore::Flush() {
    listChanged_ = false;
    Json metadata(Json::Object{});
    metadata.Set(kLastProfile, Json(active_));
    metadata.Set(kPreferences, ToJson(preferences));
    root_.Set(kMetadata, std::move(metadata));

    const std::string text = root_.Dump();
    if (text == written_) {
        return true;
    }
    if (!WriteFileSafely(file_, text)) {
        error_ = "ETUSettings.json could not be saved. Move ETU-Macros.exe to a folder where files can be created.";
        return false;
    }
    written_ = text;
    return true;
}

}