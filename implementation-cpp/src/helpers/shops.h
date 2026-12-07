#pragma once
#include <array>
#include <ctime>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "wire.h"

namespace shops {

using json = wire::json;

inline constexpr std::array<long long, 10> MARKET_REFRESH_COSTS = {
    10, 20, 30, 30, 30, 50, 50, 50, 50, 50};
inline constexpr long long MARKET_MAX_REFRESHES =
    static_cast<long long>(MARKET_REFRESH_COSTS.size());

inline constexpr std::array<int, 2> MARKET_RESET_HOURS = {11, 23};

inline constexpr long long MARKET_DISCOUNT_PERCENT = 10;
inline constexpr double MARKET_DISCOUNT_CHANCE = 2.0 / 15.0;

inline constexpr long long MUSIC_UNLOCK_ITEM_ID = 130001;
inline constexpr long long MUSIC_UNLOCK_COST = 10;
inline constexpr long long MUSIC_SCORE_ITEM_ID = 130001;
inline constexpr long long MUSIC_SCORE_COST = 1;

using MarketFrame = std::tuple<long long, long long, std::optional<long long>>;

bool available(const json& start_date, const json& end_date,
               std::optional<std::time_t> now = std::nullopt);

std::pair<json, json> exchange_shop_thing(long long m_exchange_shop_thing_id);

json market_frame(long long market_frame_thing_master_id);

json permanent_market_thing(long long permanent_market_thing_master_id);

json jewel_shop_item(long long m_jewel_shop_item_id);

std::optional<long long> live_music_master_id(long long live_master_id);

std::vector<MarketFrame> roll_market(std::mt19937_64* rng = nullptr);

long long market_reset(long long now_micros);

std::optional<long long> refresh_cost(long long refresh_times);

std::optional<long long> period_until(std::optional<long long> replace_type,
                                      std::optional<std::time_t> now = std::nullopt);

std::optional<std::set<std::string>> charge(long long user_id, long long thing_type,
                                            long long thing_id, long long quantity);

}
