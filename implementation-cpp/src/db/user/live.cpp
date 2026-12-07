#include "db/user.h"

#include <string>
#include <vector>

namespace db {
namespace user {

SelectQuery next_live_id() {
    return SelectQuery(
        "SequenceValueModel",
        "UPDATE \"sequences\" SET \"value\" = \"value\" + 1 WHERE \"name\" = $1 RETURNING \"value\"",
        std::string("live_id_seq"));
}

ExecutableQuery update_player_rate(long long user_id, double rate) {
    return ExecutableQuery(
        "UPDATE \"user_profile\" SET \"playerRate\" = $2 WHERE \"userId\" = $1",
        user_id,
        rate);
}

ExecutableQuery update_music_releases(
    long long user_id,
    const std::vector<std::tuple<long long, bool, long long>>& changes) {
    std::vector<std::string> rows;
    std::vector<json> args;
    args.emplace_back(user_id);
    for (const auto& change : changes) {
        int n = static_cast<int>(args.size());
        rows.push_back("($" + std::to_string(n + 1) + ", $" + std::to_string(n + 2) +
                       ", $" + std::to_string(n + 3) + ")");
        args.emplace_back(std::get<0>(change));
        args.emplace_back(std::get<1>(change));
        args.emplace_back(std::get<2>(change));
    }
    std::string values;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        if (i) values += ", ";
        values += rows[i];
    }
    ExecutableQuery q;
    q.sql = "WITH v(id, stella, status) AS (VALUES " + values + ") "
            "UPDATE \"music\" AS m SET \"stellaReleased\" = v.stella, "
            "\"olivierReleaseStatus\" = v.status "
            "FROM v "
            "WHERE m.\"userId\" = $1 AND m.\"id\" = v.id";
    q.args = std::move(args);
    return q;
}

ExecutableQuery delete_active_lives(long long user_id) {
    return ExecutableQuery("DELETE FROM \"active_live\" WHERE \"userId\" = $1", user_id);
}

ExecutableQuery create_active_live(
    long long user_id,
    long long live_id,
    long long live_master_id,
    long long party_id,
    long long live_setting_master_id,
    bool stamina_spent,
    bool is_auto_play,
    long long stamina_cost) {
    return ExecutableQuery(
        "INSERT INTO \"active_live\" "
        "(\"userId\", \"id\", \"liveMasterId\", \"partyId\", \"liveSettingMasterId\", \"staminaSpent\", \"isAutoPlay\", \"staminaCost\") "
        "VALUES ($1, $2, $3, $4, $5, $6, $7, $8)",
        user_id,
        live_id,
        live_master_id,
        party_id,
        live_setting_master_id,
        stamina_spent,
        is_auto_play,
        stamina_cost);
}

SelectQuery get_active_live(long long user_id) {
    return SelectQuery(
        "ActiveLiveModel", "SELECT * FROM \"active_live\" WHERE \"userId\" = $1", user_id);
}

ExecutableQuery update_live_result(
    long long user_id,
    long long live_master_id,
    long long times_completed,
    double achievement_rate,
    double notation_rate,
    long long clear_lamp,
    long long rate_grade) {
    return ExecutableQuery(
        "UPDATE \"live\" SET \"timesCompleted\" = $3, \"achievementRate\" = $4, "
        "\"notationRate\" = $5, \"clearLamp\" = $6, \"rateGrade\" = $7 "
        "WHERE \"userId\" = $1 AND \"liveMasterId\" = $2",
        user_id,
        live_master_id,
        times_completed,
        achievement_rate,
        notation_rate,
        clear_lamp,
        rate_grade);
}

}
}
