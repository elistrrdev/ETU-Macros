#pragma once

namespace etu::process {

std::vector<DWORD> FindAll(const std::string& executable);
std::optional<DWORD> Newest(const std::vector<DWORD>& ids);
bool Suspend(DWORD id);
bool Resume(DWORD id);
DWORD ForegroundId();
HWND NewestWindow(const std::vector<DWORD>& ids);

}