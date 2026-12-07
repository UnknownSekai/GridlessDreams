#pragma once
#include <cstdint>
#include <optional>

namespace daily {

long long most_recent_reset(long long now_micros);

void refresh_daily_limits(std::optional<long long> user_id);

}
