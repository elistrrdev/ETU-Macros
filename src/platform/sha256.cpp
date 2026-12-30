#include "platform/sha256.hpp"

#include <bcrypt.h>

namespace etu::platform {

std::string Sha256(std::string_view data) {
    constexpr std::string_view kDigits = "0123456789abcdef";
    std::array<UCHAR, 32> hash{};
    auto* const bytes = reinterpret_cast<PUCHAR>(const_cast<char*>(data.data()));
    if (BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0, bytes, static_cast<ULONG>(data.size()), hash.data(),
            static_cast<ULONG>(hash.size())) < 0) {
        return {};
    }
    std::string text;
    for (const UCHAR byte : hash) {
        text += kDigits[byte >> 4];
        text += kDigits[byte & 0xF];
    }
    return text;
}

}