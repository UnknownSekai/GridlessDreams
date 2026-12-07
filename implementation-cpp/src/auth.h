#pragma once
#include <optional>
#include <string>

#include "wire.h"

namespace auth {

std::string make_jwt(long long user_id);

std::string make_session_jwt(long long user_id, const std::string& platform);

std::optional<long long> decode_jwt(const std::string& token, bool verify_exp = true);

wire::json register_(const wire::json& payload);
wire::json authenticate(const wire::json& payload);
wire::json login(const wire::json& payload = wire::json());

}
