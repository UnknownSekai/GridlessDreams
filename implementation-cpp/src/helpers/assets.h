#pragma once
#include <optional>
#include <string>
#include <utility>

namespace assets {

using BodyMd5 = std::pair<std::string, std::string>;

std::optional<BodyMd5> catalog_br(const std::string& kind, const std::string& platform);

std::optional<BodyMd5> catalog_hash(const std::string& kind, const std::string& platform);

bool local_assets_enabled();

std::optional<BodyMd5> bundle(const std::string& kind, const std::string& platform, const std::string& rel_path);

std::string official_url(const std::string& kind, const std::string& platform, const std::string& version,
                         const std::string& rel_path);

std::optional<BodyMd5> notation(const std::string& music_id, const std::string& filename);

std::string official_notation_url(const std::string& music_id, const std::string& filename);

std::optional<BodyMd5> static_content(const std::string& rel_path);

std::string official_static_url(const std::string& rel_path);

}
