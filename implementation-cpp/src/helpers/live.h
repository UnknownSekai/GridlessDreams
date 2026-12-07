#pragma once
#include <optional>
#include <utility>

#include "wire.h"

namespace live {

wire::json build_live_time_event(long long user_id, long long party_id,
                                 long long music_master_id,
                                 std::optional<long long> sense_notation_master_id = std::nullopt);

std::pair<wire::json, long long> build_live_unit(long long user_id, long long party_id,
                                                 long long live_master_id);

}
