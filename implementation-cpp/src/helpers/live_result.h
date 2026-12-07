#pragma once
#include <utility>

#include "wire.h"

namespace live_result {

bool _combo_broken(const wire::json& blocks);

int clear_lamp(bool is_cleared, const wire::json& base_score_blocks);

int good_or_worse_count(const wire::json& base_score_blocks);

int non_perfect_star_count(const wire::json& base_score_blocks);

double achievement_rate(const wire::json& base_score_blocks);

std::pair<long long, bool> play_totals(const wire::json& payload);

int rate_grade(double rate);

}
