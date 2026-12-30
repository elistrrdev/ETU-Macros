#include "platform/system.hpp"

#include "core/text.hpp"

#include <shellapi.h>

namespace etu::platform {

namespace {

constexpr DWORD kFirstPathLength = 260;

bool Launch(const wchar_t* verb, const std::wstring& target, const wchar_t* arguments) {
    SHELLEXECUTEINFOW request{};
    request.cbSize = sizeof(request);
    request.fMask = SEE_MASK_NOASYNC;
    request.lpVerb = verb;
    request.lpFile = target.c_str();
    request.lpParameters = arguments;
    request.nShow = SW_SHOWNORMAL;
    return ShellExecuteExW(&request) != FALSE;
}

}

std::filesystem::path ExecutablePath() {
    std::wstring path(kFirstPathLength, L'\0');
    while (true) {
        const DWORD length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
        if (length < path.size()) {
            path.resize(length);
            return path;
        }
        path.resize(path.size() * 2);
    }
}

std::filesystem::path ExecutableFolder() {
    return ExecutablePath().parent_path();
}

bool IsAdmin() {
    std::array<std::byte, SECURITY_MAX_SID_SIZE> administrators{};
    DWORD size = static_cast<DWORD>(administrators.size());
    BOOL member = FALSE;
    return CreateWellKnownSid(WinBuiltinAdministratorsSid, nullptr, administrators.data(), &size) &&
        CheckTokenMembership(nullptr, administrators.data(), &member) && member;
}

bool Restart() {
    return Launch(L"open", ExecutablePath().wstring(), kRestartedArgument);
}

bool RestartAsAdmin() {
    return Launch(L"runas", ExecutablePath().wstring(), kRestartedArgument);
}

void OpenLink(const char* url) {
    Launch(L"open", Widen(url), nullptr);
}

std::string_view EmbeddedFile(int resourceId) {
    const HRSRC resource = FindResourceW(nullptr, MAKEINTRESOURCEW(resourceId), RT_RCDATA);
    const HGLOBAL loaded = resource ? LoadResource(nullptr, resource) : nullptr;
    const void* data = loaded ? LockResource(loaded) : nullptr;
    if (!data) {
        return {};
    }
    return {static_cast<const char*>(data), SizeofResource(nullptr, resource)};
}

}