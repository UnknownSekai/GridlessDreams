#pragma once
#include <nlohmann/json.hpp>

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace character_level {

using json = nlohmann::ordered_json;

struct Decimal {
    long long scaled = 0;
    static constexpr long long kScale = 10;
};

bool started(const std::string& start_date, long long at);

long long released_max_level(std::optional<long long> now = std::nullopt);

long long level_cap(const nlohmann::json& user, std::optional<long long> now = std::nullopt);

std::optional<long long> experience_to_level_up(long long level);

std::optional<long long> character_rarity(long long character_master_id);

Decimal required_experience_coefficient(std::optional<long long> rarity);

long long scaled_experience(long long amount, std::optional<long long> rarity);

long long experience_to_reach(long long level, long long current_experience, long long target,
                              std::optional<long long> rarity = std::nullopt);

std::optional<json> experience_item(long long item_master_id);

std::vector<json> experience_items();

std::map<long long, long long> spend_from_pool(const std::map<long long, long long>& stock,
                                               long long needed, double bonus = 0);

}
