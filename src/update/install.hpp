#pragma once

namespace etu::update {

std::optional<std::string> ReadFile(const std::filesystem::path& file);
bool Install(const std::filesystem::path& program, const std::string& data);
bool RemoveLeftovers(const std::filesystem::path& program);

}