#include "ui/font.hpp"

#include <imgui.h>

namespace etu::ui {

namespace {

constexpr float kReferenceSize = 20.0f;

bool AddWindowsFont(const wchar_t* name) {
    std::wstring folder(MAX_PATH, L'\0');
    folder.resize(GetWindowsDirectoryW(folder.data(), MAX_PATH));
    std::ifstream stream(std::filesystem::path(folder) / L"Fonts" / name, std::ios::binary);
    const std::vector<char> font(std::istreambuf_iterator<char>(stream), {});
    if (font.empty()) {
        return false;
    }
    void* data = ImGui::MemAlloc(font.size());
    std::copy(font.begin(), font.end(), static_cast<char*>(data));
    return ImGui::GetIO().Fonts->AddFontFromMemoryTTF(data, static_cast<int>(font.size()), kReferenceSize) != nullptr;
}

}

void LoadFont() {
    if (!AddWindowsFont(L"segoeui.ttf") && !AddWindowsFont(L"tahoma.ttf")) {
        ImGui::GetIO().Fonts->AddFontDefault();
    }
}

}