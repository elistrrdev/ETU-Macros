#pragma once

namespace etu {

struct RobloxServer {
    std::string relay;
    std::string host;
};

std::optional<RobloxServer> ParseServerLine(std::string_view line);

class RobloxLog {
public:
    std::optional<RobloxServer> Poll();

private:
    std::string ReadNewLines();

    std::filesystem::path file_;
    std::streamoff position_ = 0;
};

}