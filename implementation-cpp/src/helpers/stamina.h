#pragma once
#include <cstdint>
#include <optional>

namespace stamina {

long long recovery_micros();

long long max_stamina(long long player_rank);

long long effective_stamina(long long current, long long restored_at, long long max_st, long long now);

long long restored_at(long long current, long long max_st, long long now);

bool adjust_and_check_stamina(long long user_id, long long delta, long long player_rank,
                              std::optional<long long> now = std::nullopt,
                              bool auto_max_clamp = false, bool allow_overflow = false);

}
