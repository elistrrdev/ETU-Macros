#include "platform/process.hpp"

#include "core/text.hpp"
#include "platform/handle.hpp"

#include <tlhelp32.h>

namespace etu::process {

namespace {

using ProcessFunction = LONG(NTAPI*)(HANDLE process);

ProcessFunction NativeFunction(const char* name) {
    const HMODULE library = GetModuleHandleW(L"ntdll.dll");
    return library ? reinterpret_cast<ProcessFunction>(GetProcAddress(library, name)) : nullptr;
}

bool Apply(ProcessFunction function, DWORD id) {
    if (!function) {
        return false;
    }
    const platform::UniqueHandle process = platform::Own(OpenProcess(PROCESS_SUSPEND_RESUME, FALSE, id));
    return process && function(process.get()) >= 0;
}

bool SameName(const wchar_t* left, const std::wstring& right) {
    return CompareStringOrdinal(left, -1, right.c_str(), -1, TRUE) == CSTR_EQUAL;
}

std::optional<ULONGLONG> StartTime(DWORD id) {
    const platform::UniqueHandle process = platform::Own(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, id));
    FILETIME created{};
    FILETIME exited{};
    FILETIME kernel{};
    FILETIME user{};
    if (!process || !GetProcessTimes(process.get(), &created, &exited, &kernel, &user)) {
        return std::nullopt;
    }
    return ULARGE_INTEGER{{created.dwLowDateTime, created.dwHighDateTime}}.QuadPart;
}

DWORD OwnerOf(HWND window) {
    DWORD id = 0;
    GetWindowThreadProcessId(window, &id);
    return id;
}

struct WindowSearch {
    DWORD process;
    HWND window;
};

BOOL CALLBACK FindMainWindow(HWND window, LPARAM parameter) {
    WindowSearch& search = *reinterpret_cast<WindowSearch*>(parameter);
    if (OwnerOf(window) != search.process || !IsWindowVisible(window) || GetWindow(window, GW_OWNER)) {
        return TRUE;
    }
    search.window = window;
    return FALSE;
}

}

std::vector<DWORD> FindAll(const std::string& executable) {
    std::vector<DWORD> ids;
    if (executable.empty()) {
        return ids;
    }
    const platform::UniqueHandle snapshot = platform::Own(CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0));
    if (!snapshot) {
        return ids;
    }
    const std::wstring name = Widen(executable);
    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    for (BOOL more = Process32FirstW(snapshot.get(), &entry); more; more = Process32NextW(snapshot.get(), &entry)) {
        if (entry.th32ProcessID != GetCurrentProcessId() && SameName(entry.szExeFile, name)) {
            ids.push_back(entry.th32ProcessID);
        }
    }
    return ids;
}

std::optional<DWORD> Newest(const std::vector<DWORD>& ids) {
    std::optional<DWORD> newest;
    ULONGLONG latest = 0;
    for (const DWORD id : ids) {
        const auto started = StartTime(id);
        if (started && (!newest || *started > latest)) {
            newest = id;
            latest = *started;
        }
    }
    return newest;
}

bool Suspend(DWORD id) {
    static const ProcessFunction suspend = NativeFunction("NtSuspendProcess");
    return Apply(suspend, id);
}

bool Resume(DWORD id) {
    static const ProcessFunction resume = NativeFunction("NtResumeProcess");
    return Apply(resume, id);
}

DWORD ForegroundId() {
    const HWND window = GetForegroundWindow();
    return window ? OwnerOf(window) : 0;
}

HWND NewestWindow(const std::vector<DWORD>& ids) {
    const auto newest = Newest(ids);
    if (!newest) {
        return nullptr;
    }
    WindowSearch search{*newest, nullptr};
    EnumWindows(FindMainWindow, reinterpret_cast<LPARAM>(&search));
    return search.window;
}

}