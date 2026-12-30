#pragma once

namespace etu::platform {

inline constexpr const wchar_t* kRestartedArgument = L"--restarted";

std::filesystem::path ExecutablePath();
std::filesystem::path ExecutableFolder();
bool IsAdmin();
bool Restart();
bool RestartAsAdmin();
void OpenLink(const char* url);
std::string_view EmbeddedFile(int resourceId);

}