#pragma once
#include <vector>

#include "wire.h"

namespace live_drops {

using wire::json;

std::vector<json> resolve_frames(long long live_setting_master_id,
                                 bool stamina_consumed = true,
                                 long long score = 0,
                                 long long star_act_count = 0,
                                 double achievement_rate = 0.0);

std::vector<json> grant_frames(long long user_id, const std::vector<json>& frames);

}
