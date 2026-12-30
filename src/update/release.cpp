#include "update/release.hpp"

#include "config/json.hpp"
#include "core/version.hpp"

#include <charconv>

namespace etu::update {

namespace {

constexpr std::string_view kHashPrefix = "sha256:";
constexpr std::size_t kHashLength = 64;

using VersionNumbers = std::array<int, 4>;

std::optional<VersionNumbers> ParseVersion(std::string_view text) {
    VersionNumbers numbers{};
    const char* position = text.data();
    const char* const end = position + text.size();
    for (int& number : numbers) {
        const auto [next, error] = std::from_chars(position, end, number);
        if (error != std::errc{} || number < 0) {
            return std::nullopt;
        }
        if (next == end) {
            return numbers;
        }
        if (*next != '.') {
            return std::nullopt;
        }
        position = next + 1;
    }
    return std::nullopt;
}

std::string TextOf(const Json& json, std::string_view key) {
    const Json* member = json.Find(key);
    const std::string* text = member ? member->AsString() : nullptr;
    return text ? *text : std::string();
}

bool IsSet(const Json& json, std::string_view key) {
    const Json* member = json.Find(key);
    const bool* value = member ? member->AsBool() : nullptr;
    return value && *value;
}

std::optional<Release> ReadRelease(const Json& json) {
    const Json* assets = json.Find("assets");
    if (IsSet(json, "draft") || IsSet(json, "prerelease") || !assets || !assets->AsArray()) {
        return std::nullopt;
    }
    for (const Json& asset : *assets->AsArray()) {
        const std::string url = TextOf(asset, "browser_download_url");
        const std::string digest = TextOf(asset, "digest");
        const bool hashed = digest.starts_with(kHashPrefix) && digest.size() == kHashPrefix.size() + kHashLength;
        if (TextOf(asset, "name") == kReleaseFile && url.starts_with(kDownloadUrl) && hashed) {
            return Release{TextOf(json, "tag_name"), url, digest.substr(kHashPrefix.size())};
        }
    }
    return std::nullopt;
}

}

bool IsNewer(std::string_view version, std::string_view than) {
    const auto numbers = ParseVersion(version);
    const auto other = ParseVersion(than);
    return numbers && other && *numbers > *other;
}

std::optional<Release> NewestRelease(std::string_view releases, std::string_view current) {
    const auto json = Json::Parse(releases);
    if (!json || !json->AsArray()) {
        return std::nullopt;
    }
    std::optional<Release> newest;
    for (const Json& entry : *json->AsArray()) {
        auto release = ReadRelease(entry);
        if (release && IsNewer(release->version, newest ? std::string_view(newest->version) : current)) {
            newest = std::move(release);
        }
    }
    return newest;
}

}