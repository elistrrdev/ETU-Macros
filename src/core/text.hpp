#pragma once

namespace etu {

std::wstring Widen(std::string_view text);
std::string Narrow(std::wstring_view text);
std::string Trim(std::string_view text);

}