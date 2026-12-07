#pragma once
#include <optional>
#include <string>
#include <tuple>
#include <vector>

#include "wire.h"

namespace things {

using json = wire::json;

using ThingTriple = std::tuple<long long, long long, long long>;

std::optional<std::string> present_type(long long thing_type);

json grant_thing(long long user_id, long long thing_type, long long thing_id, long long quantity);

std::vector<json> grant_things(long long user_id, const std::vector<ThingTriple>& things);

std::vector<json> grant_things_consolidated(long long user_id, const std::vector<ThingTriple>& things);

int repair_dual_cards();

}
