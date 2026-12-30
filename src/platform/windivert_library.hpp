#pragma once

#include "platform/handle.hpp"

#include <windivert.h>

namespace etu {

class WinDivertLibrary {
public:
    WinDivertLibrary() = default;
    ~WinDivertLibrary();
    WinDivertLibrary(const WinDivertLibrary&) = delete;
    WinDivertLibrary& operator=(const WinDivertLibrary&) = delete;

    bool Load(std::string& error, bool ownFiles = false);
    void Unload();
    static void RemoveFiles();

    decltype(&WinDivertOpen) open = nullptr;
    decltype(&WinDivertRecv) receive = nullptr;
    decltype(&WinDivertSend) send = nullptr;
    decltype(&WinDivertShutdown) shutdown = nullptr;
    decltype(&WinDivertClose) close = nullptr;
    decltype(&WinDivertHelperParsePacket) parsePacket = nullptr;

private:
    std::string Prepare(bool ownFiles);
    std::string LockFiles(bool ownFiles);
    bool LoadFunctions();
    std::string TryDriver() const;

    HMODULE module_ = nullptr;
    std::vector<platform::UniqueHandle> files_;
};

}