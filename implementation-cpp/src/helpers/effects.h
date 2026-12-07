#pragma once
#include <map>
#include <optional>
#include <tuple>
#include <utility>
#include <vector>

#include "generated/enums_generated.h"
#include "wire.h"

namespace effects {

using json = wire::json;

struct AppliedEffect {
    json master;
    long long level;
    long long source = enums::EffectSourceTypes::Other;
};

json party_composition(const std::vector<json>& members);

std::vector<AppliedEffect> collect_slot_effects(
    const std::optional<json>& sense_master,
    const std::optional<json>& star_act_master,
    long long sense_level,
    const std::optional<json>& accessory,
    const std::optional<json>& poster = std::nullopt,
    const std::optional<json>& comp = std::nullopt,
    long long bonus_flags = 0,
    bool is_leader = false);

std::vector<AppliedEffect> filter_target_effects(
    const std::vector<AppliedEffect>& effects, const json& actor_dict);

std::pair<std::vector<AppliedEffect>, std::vector<AppliedEffect>> range_split(
    const std::vector<AppliedEffect>& effects);

std::vector<AppliedEffect> album_effects(
    long long album_level, const std::optional<json>& comp = std::nullopt);

std::vector<AppliedEffect> bloom_effects(
    long long bloom_group_master_id, long long bloom_stage,
    const std::optional<json>& comp = std::nullopt);

std::vector<AppliedEffect> circle_effects(
    long long company, const std::map<long long, long long>& circle_levels,
    const std::optional<json>& comp = std::nullopt);

std::vector<AppliedEffect> leader_sense_effects(
    const std::optional<json>& leader_cm, const std::optional<json>& member_cm);

double sum_by_type_and_source(
    const std::vector<AppliedEffect>& effects, long long effect_type,
    std::optional<long long> calc_type = std::nullopt,
    std::optional<long long> source_type = std::nullopt);

double sum_by_type(const std::vector<AppliedEffect>& effects, long long effect_type,
                   std::optional<long long> calc_type = std::nullopt);

std::tuple<long long, long long, long long> base_stat_bonus(
    const std::vector<AppliedEffect>& effects);

std::tuple<long long, long long, long long> component_flat_bonus(
    const std::vector<AppliedEffect>& effects);

long long max_principal(const std::vector<AppliedEffect>& effects);

double base_correction(const std::vector<AppliedEffect>& effects);

std::map<long long, std::tuple<long long, long long, long long>>
component_percent_bonuses_by_source(const std::vector<AppliedEffect>& effects);

std::map<long long, long long> performance_percent_bonuses_by_source(
    const std::vector<AppliedEffect>& effects);

double final_performance_multiplier(const std::vector<AppliedEffect>& effects);

std::vector<long long> added_lights(const std::vector<AppliedEffect>& effects,
                                    long long sense_type);

std::vector<long long> start_lights(const std::vector<AppliedEffect>& effects,
                                    long long sense_type = 0);

std::map<long long, long long> decrease_require_lights(
    const std::vector<AppliedEffect>& effects);

std::vector<json> start_effects(const std::vector<AppliedEffect>& effects,
                                long long actor_id, long long start_order = 0);

}
