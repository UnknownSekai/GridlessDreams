#pragma once
#include <optional>
#include <string>
#include <utility>

#include "wire.h"

namespace account_link {

constexpr long long CONFIRMATION_TTL_SECONDS = 600;

std::pair<wire::json, std::optional<long long>> register_take_over_password(
    std::optional<long long> user_id, const std::string& password);

wire::json get_confirmation_code(std::optional<long long> user_id);

wire::json get_take_over_account(const std::string& linkage_code,
                                 const std::string& password);

}
