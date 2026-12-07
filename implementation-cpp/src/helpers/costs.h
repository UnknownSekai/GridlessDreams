#pragma once
#include <map>
#include <optional>

namespace costs {

using ItemMap = std::map<long long, long long>;

ItemMap item_stock(long long user_id);

bool pay_items(long long user_id, const ItemMap& cost,
               const std::optional<ItemMap>& stock = std::nullopt);

bool pay_coin(long long user_id, long long amount);

}
