#pragma once
#include <optional>
#include <string>
#include <tuple>
#include <vector>

#include "wire.h"

namespace episodes {

using Meta = std::tuple<std::optional<std::string>, long long, long long>;

using RewardThing = std::tuple<long long, long long, long long>;

std::optional<std::string> scene_bin_name(long long episode_id);

std::optional<Meta> _local_meta(long long episode_id);

std::optional<wire::json> episode_result(long long episode_id);

std::vector<RewardThing> episode_read_reward_things(long long episode_id);

std::vector<RewardThing> episode_readall_reward_things(long long episode_id);

std::optional<std::string> episode_scene_bin(long long episode_id);

}
