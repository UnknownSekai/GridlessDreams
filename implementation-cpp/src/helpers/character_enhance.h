#pragma once
#include <nlohmann/json.hpp>

#include <map>
#include <optional>
#include <tuple>
#include <utility>
#include <vector>

namespace character_enhance {

using json = nlohmann::ordered_json;

using item_counts = std::map<long long, long long>;

const json* character_master(long long character_master_id);

long long max_awakening_phase(const json& master);

std::optional<item_counts> awakening_cost(const json& master, long long phase);

long long max_sense_level(const json& master);

std::optional<item_counts> sense_enhance_cost(const json& master, long long level_from, long long level_to);

long long max_talent_stage(const json& master, std::optional<long long> now = std::nullopt);

std::optional<item_counts> bloom_cost(const json& master, long long stage_from, long long stage_to,
                                      const item_counts& stock);

std::vector<std::tuple<long long, long long, long long>> bloom_rewards(const json& master, long long stage_from,
                                                                       long long stage_to);

const json* _bloom_step(long long rarity, long long stage);
const json* _piece(long long character_master_id, long long bloom_item_type);
std::pair<std::optional<long long>, long long> _generic_piece(const json& master, const json& step,
                                                              const json& piece);

}
