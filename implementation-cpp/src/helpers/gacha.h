#pragma once
#include <ctime>
#include <map>
#include <optional>
#include <random>
#include <tuple>
#include <utility>
#include <vector>

#include "wire.h"

namespace gacha {

using json = wire::json;

using ThingTriple = std::tuple<long long, long long, long long>;

struct Lineup {
  std::vector<json> normal_probabilities;
  std::vector<json> fixed_probabilities;
  std::vector<json> normal_items;
  std::vector<json> fixed_items;
};

std::optional<Lineup> lineup(long long gacha_master_id);

std::pair<long long, long long> emission_flags(long long gacha_master_id);

std::pair<json, json> detail_of(long long gacha_detail_master_id);

std::vector<json> roll_prizes(const json& gacha, const json& detail,
                              std::mt19937_64* rng = nullptr);

std::vector<ThingTriple> dupe_conversion(const json& gacha, const json& thing);

std::optional<long long> dai_piece_item(long long character_master_id);

long long poster_max_phase(long long poster_master_id);

std::optional<long long> piece_item(long long character_master_id);

std::vector<ThingTriple> piece_bonus(const json& gacha, const json& thing);

std::vector<long long> active_gacha_ids(std::optional<std::time_t> now = std::nullopt);

std::vector<json> roll_limits(long long gacha_master_id,
                              const std::map<long long, long long>& used);

}
