#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace jwtcrypto {

std::array<uint8_t, 32> sha256(const uint8_t* data, size_t len);
std::array<uint8_t, 32> sha256(const std::string& data);

std::array<uint8_t, 32> hmac_sha256(const uint8_t* key, size_t keylen,
                                    const uint8_t* msg, size_t msglen);
std::array<uint8_t, 32> hmac_sha256(const std::string& key, const std::string& msg);

std::string base64url_encode(const uint8_t* data, size_t len);
std::string base64url_encode(const std::string& data);
std::string base64url_decode(const std::string& in, bool* ok = nullptr);

}
