#include "platform/windivert_library.hpp"

#include "platform/resource_ids.hpp"
#include "platform/system.hpp"

#include <winsvc.h>

namespace etu {

using namespace std::chrono_literals;

namespace {

constexpr const wchar_t* kServiceName = L"WinDivert";
constexpr int kStopSteps = 50;
constexpr auto kStopStep = 20ms;

struct EmbeddedPart {
    const wchar_t* name;
    int resource;
    bool isDriver;
};

constexpr EmbeddedPart kLibraryPart{L"WinDivert.dll", resources::kWinDivertDll, false};
constexpr EmbeddedPart kDriverPart{L"WinDivert64.sys", resources::kWinDivertDriver, true};
constexpr std::array<EmbeddedPart, 2> kParts{kLibraryPart, kDriverPart};

struct ServiceCloser {
    void operator()(SC_HANDLE service) const { CloseServiceHandle(service); }
};

using UniqueService = std::unique_ptr<std::remove_pointer_t<SC_HANDLE>, ServiceCloser>;

std::filesystem::path PathOf(const EmbeddedPart& part) {
    return platform::ExecutableFolder() / part.name;
}

void WriteWhenMissing(const std::filesystem::path& path, std::string_view content) {
    if (content.empty()) {
        return;
    }
    platform::UniqueHandle file = platform::Own(CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr));
    if (!file) {
        return;
    }
    DWORD written = 0;
    const bool complete = WriteFile(file.get(), content.data(), static_cast<DWORD>(content.size()), &written, nullptr) &&
        written == content.size();
    file.reset();
    if (!complete) {
        DeleteFileW(path.c_str());
    }
}

platform::UniqueHandle OpenLocked(const std::filesystem::path& path) {
    return platform::Own(CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));
}

bool HasContent(HANDLE file, std::string_view expected) {
    LARGE_INTEGER size{};
    if (!file || expected.empty() || !GetFileSizeEx(file, &size) || size.QuadPart != static_cast<LONGLONG>(expected.size())) {
        return false;
    }
    std::string content(expected.size(), '\0');
    DWORD read = 0;
    return ReadFile(file, content.data(), static_cast<DWORD>(content.size()), &read, nullptr) && read == expected.size() &&
        content == expected;
}

bool EndsWith(std::wstring_view text, std::wstring_view end) {
    if (text.size() < end.size()) {
        return false;
    }
    const std::wstring_view tail = text.substr(text.size() - end.size());
    const int length = static_cast<int>(end.size());
    return CompareStringOrdinal(tail.data(), length, end.data(), length, TRUE) == CSTR_EQUAL;
}

std::wstring BinaryPathOf(SC_HANDLE service) {
    DWORD size = 0;
    QueryServiceConfigW(service, nullptr, 0, &size);
    std::vector<std::max_align_t> buffer(size / sizeof(std::max_align_t) + 1);
    auto* const config = reinterpret_cast<QUERY_SERVICE_CONFIGW*>(buffer.data());
    if (size == 0 || !QueryServiceConfigW(service, config, size, &size) || !config->lpBinaryPathName) {
        return {};
    }
    return config->lpBinaryPathName;
}

void StopDriver(const std::filesystem::path& driver) {
    const UniqueService manager(OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT));
    if (!manager) {
        return;
    }
    constexpr DWORD kAccess = SERVICE_QUERY_CONFIG | SERVICE_QUERY_STATUS | SERVICE_STOP;
    const UniqueService service(OpenServiceW(manager.get(), kServiceName, kAccess));
    if (!service || !EndsWith(BinaryPathOf(service.get()), driver.native())) {
        return;
    }
    SERVICE_STATUS status{};
    ControlService(service.get(), SERVICE_CONTROL_STOP, &status);
    for (int step = 0; step < kStopSteps; ++step) {
        if (!QueryServiceStatus(service.get(), &status) || status.dwCurrentState == SERVICE_STOPPED) {
            return;
        }
        std::this_thread::sleep_for(kStopStep);
    }
}

void RemovePart(const EmbeddedPart& part) {
    const std::filesystem::path path = PathOf(part);
    if (!HasContent(OpenLocked(path).get(), platform::EmbeddedFile(part.resource))) {
        return;
    }
    if (part.isDriver) {
        StopDriver(path);
    }
    if (!DeleteFileW(path.c_str())) {
        MoveFileExW(path.c_str(), nullptr, MOVEFILE_DELAY_UNTIL_REBOOT);
    }
}

std::string DriverErrorText(DWORD error) {
    const std::string number = " (Windows error " + std::to_string(error) + ")";
    switch (error) {
    case ERROR_FILE_NOT_FOUND:
        return "Windows did not find WinDivert64.sys. Your antivirus may have removed it." + number;
    case ERROR_ACCESS_DENIED:
        return "Windows did not allow the WinDivert driver to start. Start ETU as admin." + number;
    case ERROR_INVALID_IMAGE_HASH:
        return "Windows does not accept the signature of the WinDivert driver." + number;
    case ERROR_DRIVER_BLOCKED:
        return "Windows or your antivirus blocks the WinDivert driver." + number;
    case ERROR_DRIVER_FAILED_PRIOR_UNLOAD:
        return "Another version of WinDivert is still loaded. Restart Windows and try again." + number;
    default:
        return "The WinDivert driver did not start." + number;
    }
}

template <class Function>
bool Find(HMODULE module, const char* name, Function& function) {
    function = reinterpret_cast<Function>(GetProcAddress(module, name));
    return function != nullptr;
}

}

WinDivertLibrary::~WinDivertLibrary() {
    Unload();
}

bool WinDivertLibrary::Load(std::string& error, bool ownFiles) {
    if (module_) {
        return true;
    }
    std::string problem = Prepare(ownFiles);
    if (problem.empty()) {
        return true;
    }
    error = std::move(problem);
    Unload();
    return false;
}

std::string WinDivertLibrary::Prepare(bool ownFiles) {
    std::string problem = LockFiles(ownFiles);
    if (!problem.empty()) {
        return problem;
    }
    if (!LoadFunctions()) {
        return "WinDivert.dll could not be loaded (Windows error " + std::to_string(GetLastError()) + ").";
    }
    return TryDriver();
}

std::string WinDivertLibrary::LockFiles(bool ownFiles) {
    for (const EmbeddedPart& part : kParts) {
        const std::filesystem::path path = PathOf(part);
        const std::string_view content = platform::EmbeddedFile(part.resource);
        WriteWhenMissing(path, content);
        platform::UniqueHandle file = OpenLocked(path);
        if (!file) {
            return "The WinDivert files could not be written beside ETU. Move ETU to another folder or check your antivirus.";
        }
        const bool allowed = ownFiles || HasContent(file.get(), content);
        files_.push_back(std::move(file));
        if (!allowed) {
            return "There is another WinDivert file beside ETU. Delete WinDivert.dll and WinDivert64.sys, or allow your own files on this page.";
        }
    }
    return {};
}

bool WinDivertLibrary::LoadFunctions() {
    module_ = LoadLibraryExW(PathOf(kLibraryPart).c_str(), nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    return module_ && Find(module_, "WinDivertOpen", open) && Find(module_, "WinDivertRecv", receive) &&
        Find(module_, "WinDivertSend", send) && Find(module_, "WinDivertShutdown", shutdown) &&
        Find(module_, "WinDivertClose", close) && Find(module_, "WinDivertHelperParsePacket", parsePacket);
}

std::string WinDivertLibrary::TryDriver() const {
    const HANDLE handle = open("false", WINDIVERT_LAYER_NETWORK, 0, WINDIVERT_FLAG_SNIFF);
    if (handle == INVALID_HANDLE_VALUE) {
        return DriverErrorText(GetLastError());
    }
    close(handle);
    return {};
}

void WinDivertLibrary::Unload() {
    if (module_) {
        FreeLibrary(module_);
        module_ = nullptr;
    }
    if (!files_.empty()) {
        files_.clear();
        RemoveFiles();
    }
}

void WinDivertLibrary::RemoveFiles() {
    for (const EmbeddedPart& part : kParts) {
        RemovePart(part);
    }
}

}