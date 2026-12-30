#pragma once

#include <stop_token>

namespace etu::platform {

std::optional<std::string> Download(const std::string& url, std::stop_token stop);

}