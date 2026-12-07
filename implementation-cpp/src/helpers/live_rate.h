#pragma once
#include <optional>
#include <utility>
#include <vector>

namespace live_rate {

double live_rate(int level, double rate);

std::optional<double> chart_live_rate(long long live_master_id, double rate);

double total_of_live_rates(const std::vector<double>& rates);

double total_rate(const std::vector<std::pair<long long, double>>& pairs);

std::pair<double, double> chart_live_rate_result(long long live_master_id, double this_rate,
                                                 double prev_rate);

std::optional<int> olivier_sp_rate_points(long long live_master_id, double rate, int clear_lamp,
                                          int loss_count);

}
