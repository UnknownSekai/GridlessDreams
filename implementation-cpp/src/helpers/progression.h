#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "wire.h"

namespace game_state {
struct State;
}

namespace progression {

using json = wire::json;

using Slot = std::pair<long long, std::optional<long long>>;

const nlohmann::json& rules();

json daily(game_state::State& s, std::optional<long long> now = std::nullopt);

void use_daily(game_state::State& s, const std::string& field);

void context(game_state::State& s, const std::string& mode, long long ident,
             const json& extra);

std::vector<Slot> lesson_slots(const json& row);

json stored_slots(const std::vector<Slot>& slots);

json lesson_party(game_state::State& s, long long base);

json rank_xp(game_state::State& s, long long amount);

void finish_lesson(game_state::State& s, long long base, const json& p,
                   json& result);

std::tuple<json, std::vector<json>, long long> find_course(long long detail_id);

void finish_course(game_state::State& s, long long ident, const json& p,
                   json& result);

void finish_context(game_state::State& s, const json& context_row, const json& p,
                    json& result);

}
