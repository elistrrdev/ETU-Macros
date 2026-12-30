#include "platform/download.hpp"

#include "core/text.hpp"

#include <winhttp.h>

namespace etu::platform {

namespace {

constexpr const wchar_t* kUserAgent = L"ETU-Macros";
constexpr int kConnectMs = 10000;
constexpr int kTransferMs = 30000;
constexpr std::size_t kLargestDownload = 64 * 1024 * 1024;

class Handle {
public:
    explicit Handle(HINTERNET handle) : handle_(handle) {}
    ~Handle() { Close(); }
    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;

    HINTERNET Get() const { return handle_.load(std::memory_order_acquire); }

    void Close() {
        if (const HINTERNET handle = handle_.exchange(nullptr, std::memory_order_acq_rel)) {
            WinHttpCloseHandle(handle);
        }
    }

private:
    std::atomic<HINTERNET> handle_;
};

struct Address {
    std::wstring host;
    std::wstring path;
};

std::optional<Address> Split(const std::string& url) {
    const std::wstring wide = Widen(url);
    URL_COMPONENTS parts{};
    parts.dwStructSize = sizeof(parts);
    parts.dwHostNameLength = static_cast<DWORD>(-1);
    parts.dwUrlPathLength = static_cast<DWORD>(-1);
    if (!WinHttpCrackUrl(wide.c_str(), 0, 0, &parts) || parts.nScheme != INTERNET_SCHEME_HTTPS) {
        return std::nullopt;
    }
    return Address{std::wstring(parts.lpszHostName, parts.dwHostNameLength), std::wstring(parts.lpszUrlPath)};
}

DWORD NumberHeader(const Handle& request, DWORD header, DWORD fallback) {
    DWORD value = 0;
    DWORD size = sizeof(value);
    const BOOL found = WinHttpQueryHeaders(request.Get(), header | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
        &value, &size, WINHTTP_NO_HEADER_INDEX);
    return found ? value : fallback;
}

std::optional<std::string> ReadBody(const Handle& request) {
    std::string body;
    while (body.size() <= kLargestDownload) {
        DWORD available = 0;
        if (!WinHttpQueryDataAvailable(request.Get(), &available)) {
            return std::nullopt;
        }
        if (available == 0) {
            return body;
        }
        const std::size_t before = body.size();
        body.resize(before + available);
        DWORD read = 0;
        if (!WinHttpReadData(request.Get(), body.data() + before, available, &read)) {
            return std::nullopt;
        }
        body.resize(before + read);
    }
    return std::nullopt;
}

}

std::optional<std::string> Download(const std::string& url, std::stop_token stop) {
    const auto address = Split(url);
    if (!address) {
        return std::nullopt;
    }
    const Handle session(WinHttpOpen(kUserAgent, WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME,
        WINHTTP_NO_PROXY_BYPASS, 0));
    if (!session.Get()) {
        return std::nullopt;
    }
    WinHttpSetTimeouts(session.Get(), kConnectMs, kConnectMs, kTransferMs, kTransferMs);
    const Handle connection(WinHttpConnect(session.Get(), address->host.c_str(), INTERNET_DEFAULT_HTTPS_PORT, 0));
    if (!connection.Get()) {
        return std::nullopt;
    }
    Handle request(WinHttpOpenRequest(connection.Get(), L"GET", address->path.c_str(), nullptr, WINHTTP_NO_REFERER,
        WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE | WINHTTP_FLAG_REFRESH));
    const std::stop_callback cancel(stop, [&request] { request.Close(); });

    if (!WinHttpSendRequest(request.Get(), WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
        !WinHttpReceiveResponse(request.Get(), nullptr) ||
        NumberHeader(request, WINHTTP_QUERY_STATUS_CODE, 0) != HTTP_STATUS_OK) {
        return std::nullopt;
    }
    const DWORD expected = NumberHeader(request, WINHTTP_QUERY_CONTENT_LENGTH, 0);
    auto body = ReadBody(request);
    if (stop.stop_requested() || !body || body->size() < expected) {
        return std::nullopt;
    }
    return body;
}

}