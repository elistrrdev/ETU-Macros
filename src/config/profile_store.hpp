#pragma once

#include "config/json.hpp"
#include "config/preferences.hpp"
#include "core/settings.hpp"

namespace etu {

class ProfileStore {
public:
    static constexpr const char* kDefaultProfile = "(default)";

    explicit ProfileStore(std::filesystem::path file);

    Settings Open();
    std::vector<std::string> Names() const;
    const std::string& Active() const { return active_; }
    bool Contains(const std::string& name) const;
    bool IsFree(const std::string& name) const;

    Settings Load(const std::string& name);
    void SaveActive(const Settings& settings);
    std::string Duplicate(const std::string& name);
    void Rename(const std::string& from, const std::string& to);
    void Remove(const std::string& name);
    std::string FreshName() const;

    bool Flush();
    bool HasListChanges() const { return listChanged_; }
    const std::string& Error() const { return error_; }

    Preferences preferences;

private:
    void SaveAs(const std::string& name, const Settings& settings);
    Json Profile(const std::string& name) const;

    std::filesystem::path file_;
    Json root_;
    std::string active_;
    std::string written_;
    std::string error_;
    bool listChanged_ = false;
};

}