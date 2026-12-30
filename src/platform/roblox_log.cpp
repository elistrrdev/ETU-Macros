#include "platform/roblox_log.hpp"

#include <shlobj.h>
#include <ws2tcpip.h>

namespace etu {

namespace fs = std::filesystem;

namespace {

constexpr std::string_view kRelayAddress = "UDMUX Address = ";
constexpr std::string_view kHostAddress = "RCC Server Address = ";
constexpr std::string_view kConnecting = "Connecting to ";
constexpr std::string_view kRelayServer = "UDMUX server ";
constexpr std::string_view kHostServer = "RCC server ";
constexpr std::string_view kAddressEnd = ", \r\n";
constexpr std::string_view kAddressWithPortEnd = ":, \r\n";

bool Contains(std::string_view line, std::string_view marker) {
    return line.find(marker) != std::string_view::npos;
}

bool IsPublicAddress(const std::string& address) {
    IN_ADDR parsed{};
    if (InetPtonA(AF_INET, address.c_str(), &parsed) != 1) {
        return false;
    }
    const auto& parts = parsed.S_un.S_un_b;
    const bool reserved = parts.s_b1 == 0 || parts.s_b1 == 10 || parts.s_b1 == 127 || parts.s_b1 == 172;
    return !reserved && !(parts.s_b1 == 192 && parts.s_b2 == 168);
}

std::string AddressAfter(std::string_view line, std::string_view marker, std::string_view end) {
    const std::size_t found = line.find(marker);
    if (found == std::string_view::npos) {
        return {};
    }
    const std::string_view rest = line.substr(found + marker.size());
    std::string address(rest.substr(0, rest.find_first_of(end)));
    return IsPublicAddress(address) ? address : std::string();
}

RobloxServer ServerIn(std::string_view line) {
    if (Contains(line, kRelayAddress)) {
        return {AddressAfter(line, kRelayAddress, kAddressEnd), AddressAfter(line, kHostAddress, kAddressEnd)};
    }
    if (!Contains(line, kConnecting)) {
        return {};
    }
    if (!Contains(line, kRelayServer) && !Contains(line, kHostServer)) {
        return {{}, AddressAfter(line, kConnecting, kAddressWithPortEnd)};
    }
    return {AddressAfter(line, kRelayServer, kAddressWithPortEnd), AddressAfter(line, kHostServer, kAddressWithPortEnd)};
}

fs::path LogFolder() {
    PWSTR found = nullptr;
    const HRESULT result = SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &found);
    const std::unique_ptr<wchar_t, decltype(&CoTaskMemFree)> path(found, CoTaskMemFree);
    return SUCCEEDED(result) ? fs::path(path.get()) / L"Roblox" / L"logs" : fs::path();
}

fs::path NewestFile(const fs::path& folder) {
    fs::path newest;
    fs::file_time_type latest{};
    std::error_code error;
    for (fs::directory_iterator entry(folder, error), end; !error && entry != end; entry.increment(error)) {
        std::error_code entryError;
        const bool regular = entry->is_regular_file(entryError);
        const fs::file_time_type written = entry->last_write_time(entryError);
        if (regular && !entryError && (newest.empty() || written > latest)) {
            newest = entry->path();
            latest = written;
        }
    }
    return newest;
}

}

std::optional<RobloxServer> ParseServerLine(std::string_view line) {
    RobloxServer server = ServerIn(line);
    if (server.relay.empty() && server.host.empty()) {
        return std::nullopt;
    }
    return server;
}

std::optional<RobloxServer> RobloxLog::Poll() {
    fs::path newest = NewestFile(LogFolder());
    if (newest.empty()) {
        return std::nullopt;
    }
    if (newest != file_) {
        file_ = std::move(newest);
        position_ = 0;
    }
    const std::string text = ReadNewLines();
    std::optional<RobloxServer> last;
    for (std::size_t start = 0; start < text.size();) {
        const std::size_t end = text.find('\n', start);
        if (auto server = ParseServerLine(std::string_view(text).substr(start, end - start))) {
            last = std::move(server);
        }
        start = end + 1;
    }
    return last;
}

std::string RobloxLog::ReadNewLines() {
    std::ifstream file(file_, std::ios::binary | std::ios::ate);
    const std::streamoff size = file.tellg();
    if (!file || size <= position_) {
        return {};
    }
    std::string text(static_cast<std::size_t>(size - position_), '\0');
    file.seekg(position_);
    file.read(text.data(), static_cast<std::streamsize>(text.size()));
    text.resize(static_cast<std::size_t>(file.gcount()));
    text.resize(text.rfind('\n') + 1);
    position_ += static_cast<std::streamoff>(text.size());
    return text;
}

}