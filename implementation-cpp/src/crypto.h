#pragma once
#include <cstdint>
#include <optional>
#include <vector>

namespace crypto {

using Bytes = std::vector<uint8_t>;

extern const Bytes NOTATION_KEY;
extern const Bytes MUSIC_CONFIG_KEY;

Bytes decrypt_aes(const Bytes& content, const Bytes& key);
Bytes encrypt_aes(const Bytes& plaintext, const Bytes& key,
                  std::optional<Bytes> iv = std::nullopt);

Bytes decrypt_notation(const Bytes& content, const Bytes& key = NOTATION_KEY);
Bytes encrypt_notation(const Bytes& data, const Bytes& key = NOTATION_KEY,
                       std::optional<Bytes> iv = std::nullopt);

Bytes decrypt_music_config(const Bytes& content,
                           const Bytes& key = MUSIC_CONFIG_KEY);
Bytes encrypt_music_config(const Bytes& data,
                           const Bytes& key = MUSIC_CONFIG_KEY,
                           std::optional<Bytes> iv = std::nullopt);

}
