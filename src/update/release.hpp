#pragma once

namespace etu::update {

struct Release {
    std::string version;
    std::string url;
    std::string sha256;
};

bool IsNewer(std::string_view version, std::string_view than);
std::optional<Release> NewestRelease(std::string_view releases, std::string_view current);

}