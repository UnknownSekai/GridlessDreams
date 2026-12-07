#pragma once
#include <optional>
#include <string>

namespace user_hash {

std::string hash_id(long long user_id);
std::optional<long long> unhash_id(const std::string& hashed_id);

}
