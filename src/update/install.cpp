#include "update/install.hpp"

namespace etu::update {

namespace {

std::filesystem::path WithEnding(std::filesystem::path program, const wchar_t* ending) {
    program += ending;
    return program;
}

std::filesystem::path NewFile(const std::filesystem::path& program) {
    return WithEnding(program, L".update-new");
}

std::filesystem::path OldFile(const std::filesystem::path& program) {
    return WithEnding(program, L".update-old");
}

bool Write(const std::filesystem::path& file, const std::string& data) {
    std::ofstream stream(file, std::ios::binary | std::ios::trunc);
    stream.write(data.data(), static_cast<std::streamsize>(data.size()));
    stream.close();
    return static_cast<bool>(stream);
}

bool Move(const std::filesystem::path& from, const std::filesystem::path& to) {
    return MoveFileExW(from.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != FALSE;
}

bool Remove(const std::filesystem::path& file) {
    return DeleteFileW(file.c_str()) || GetLastError() == ERROR_FILE_NOT_FOUND;
}

}

std::optional<std::string> ReadFile(const std::filesystem::path& file) {
    std::ifstream stream(file, std::ios::binary);
    if (!stream) {
        return std::nullopt;
    }
    return std::string(std::istreambuf_iterator<char>(stream), {});
}

bool Install(const std::filesystem::path& program, const std::string& data) {
    const std::filesystem::path newFile = NewFile(program);
    const std::filesystem::path oldFile = OldFile(program);
    if (!Write(newFile, data) || !Move(program, oldFile)) {
        Remove(newFile);
        return false;
    }
    if (!Move(newFile, program)) {
        Move(oldFile, program);
        Remove(newFile);
        return false;
    }
    return true;
}

bool RemoveLeftovers(const std::filesystem::path& program) {
    const bool newRemoved = Remove(NewFile(program));
    return Remove(OldFile(program)) && newRemoved;
}

}