#pragma once
#include <optional>
#include <string>

#include "wire.h"

namespace friends {

std::optional<long long> resolve_user_id(const std::optional<std::string>& value);

wire::json list_result(std::optional<long long> user_id, const std::string& kind);

wire::json block_list_result(std::optional<long long> user_id);

long long send_request(std::optional<long long> user_id,
                       const std::optional<std::string>& target_str);

long long accept_request(std::optional<long long> user_id,
                         const std::optional<std::string>& from_str);

wire::json search(std::optional<long long> user_id,
                  const std::optional<std::string>& target_str);

}
