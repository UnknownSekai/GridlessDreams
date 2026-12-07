#include "lives.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <set>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "../db.h"
#include "../db/user.h"
#include "../master_data.h"
#include "../pipeline.h"
#include "../wire.h"
#include "../helpers/live.h"
#include "../helpers/live_drops.h"
#include "../helpers/live_rate.h"
#include "../helpers/live_result.h"
#include "../helpers/music_unlock.h"
#include "../helpers/score.h"
#include "../helpers/stamina.h"
#include "../helpers/things.h"
#include "../helpers/user_data.h"
#include "generated/enums_generated.h"

namespace routes {

namespace {

using wire::json;
using db::user::create_active_live;
using db::user::delete_active_lives;
using db::user::get_active_live;
using db::user::get_lives;
using db::user::get_music_bookmarks;
using db::user::get_partys;
using db::user::get_sp_rates;
using db::user::get_users;
using db::user::next_live_id;
using db::user::update_live_result;
using db::user::update_player_rate;
using db::user::update_sp_rate_point;
using db::user::upsert_live;
using db::user::upsert_music_bookmark;
using db::user::upsert_sp_rate;

const json* _music_of(long long live_master_id) {
    static const std::unordered_map<long long, const json*> live_master = [] {
        std::unordered_map<long long, const json*> m;
        for (const json& row : master_data::table("LiveMaster"))
            m[row.at("id_").get<long long>()] = &row;
        return m;
    }();
    static const std::unordered_map<long long, const json*> music_master = [] {
        std::unordered_map<long long, const json*> m;
        for (const json& row : master_data::table("MusicMaster"))
            m[row.at("id_").get<long long>()] = &row;
        return m;
    }();
    auto lit = live_master.find(live_master_id);
    if (lit == live_master.end()) return nullptr;
    auto mit = music_master.find(lit->second->at("music_master_id").get<long long>());
    return mit != music_master.end() ? mit->second : nullptr;
}

bool _is_long_version(long long live_master_id) {
    const json* music = _music_of(live_master_id);
    return music != nullptr ? music->at("is_long_version").get<bool>() : false;
}

long long _stamina_cost(long long live_master_id, long long ratio) {
    const json* music = _music_of(live_master_id);
    long long base = music != nullptr ? music->at("stamina_consumption").get<long long>() : 0;
    return base * std::max<long long>(1, ratio);
}

double round4(double x) { return std::nearbyint(x * 10000.0) / 10000.0; }

long long pint(const json& payload, const char* key) {
    return payload.value(key, static_cast<long long>(0));
}

}

void lives_finish_and_validate(const httplib::Request& req, httplib::Response& res) {
    std::optional<long long> user_id = user_data::current_user_id(req);
    json payload = pipeline::read_request(req, "FinishLivePayload");
    if (payload.is_null()) {
        pipeline::respond(res, "FinishLiveResult", json::object());
        return;
    }
    if (!score::verify_score_blocks(payload)) {
        pipeline::respond(res, "FinishLiveResult", json::object(),
                          json::array({pipeline::fault("InvalidScoreBlockHash")}));
        return;
    }
    if (!user_id.has_value()) {
        pipeline::respond(res, "FinishLiveResult", json::object());
        return;
    }

    const json base_blocks = payload.value("base_score_blocks", json());
    const json star_blocks = payload.value("star_act_score_blocks", json());

    std::pair<long long, bool> totals = live_result::play_totals(payload);
    long long score = totals.first;
    bool is_cleared = totals.second;
    int new_lamp = live_result::clear_lamp(is_cleared, base_blocks);
    double this_rate = live_result::achievement_rate(base_blocks);

    std::optional<db::json> user = db::fetchrow(get_users(*user_id));
    std::optional<db::json> active = db::fetchrow(get_active_live(*user_id));
    bool stamina_spent = active.has_value() ? active->at("staminaSpent").get<bool>() : false;
    long long live_master_id =
        active.has_value() ? active->at("liveMasterId").get<long long>() : 0;
    std::vector<db::json> lives;
    if (live_master_id) lives = db::fetch(get_lives(*user_id));
    const db::json* existing = nullptr;
    for (const db::json& r : lives) {
        if (r.at("liveMasterId").get<long long>() == live_master_id) {
            existing = &r;
            break;
        }
    }

    long long before_lamp =
        existing != nullptr ? existing->at("clearLamp").get<long long>() : enums::ClearLamps::None_;
    double prev_rate = existing != nullptr ? existing->at("achievementRate").get<double>() : 0.0;
    bool auto_play = active.has_value() ? active->value("isAutoPlay", false) : false;
    bool score_counts = !auto_play;
    bool rating_counts = is_cleared && !auto_play;
    bool is_high_score = score_counts && this_rate > prev_rate;

    long long best_lamp =
        rating_counts ? std::max<long long>(before_lamp, new_lamp) : before_lamp;
    double best_rate = score_counts ? std::max(prev_rate, this_rate) : prev_rate;
    long long best_grade = live_result::rate_grade(best_rate);
    double effective_rate = rating_counts ? this_rate : prev_rate;
    long long times = (existing != nullptr ? existing->at("timesCompleted").get<long long>() : 0) + 1;
    double notation_rate =
        rating_counts ? live_rate::chart_live_rate(live_master_id, best_rate).value_or(0.0)
                      : (existing != nullptr ? existing->at("notationRate").get<double>() : 0.0);

    long long live_id = existing != nullptr ? existing->at("id").get<long long>() : 0;
    long long live_status =
        existing != nullptr ? existing->at("status").get<long long>() : enums::LiveReleaseStatus::None_;
    if (existing != nullptr) {
        db::execute(update_live_result(*user_id, live_master_id, times, best_rate, notation_rate,
                                       best_lamp, best_grade));
    } else if (live_master_id && score_counts) {
        std::optional<db::json> id_row = db::fetchrow(next_live_id());
        live_id = id_row.has_value() ? id_row->at("value").get<long long>() : live_master_id;
        json row = json::object();
        row["id"] = live_id;
        row["liveMasterId"] = live_master_id;
        row["timesCompleted"] = times;
        row["achievementRate"] = best_rate;
        row["notationRate"] = notation_rate;
        row["clearLamp"] = best_lamp;
        row["status"] = live_status;
        row["rateGrade"] = best_grade;
        db::execute(upsert_live(*user_id, row));
    }

    {
        auto tx = db::transaction();
        if (user.has_value() && active.has_value() && active->value("staminaCost", 0LL) > 0 &&
            !active->at("staminaSpent").get<bool>()) {
            stamina_spent = stamina::adjust_and_check_stamina(*user_id, -active->value("staminaCost", 0LL),
                                                              user->at("playerRank").get<long long>());
            if (stamina_spent) user = db::fetchrow(get_users(*user_id));
        }
        db::execute(delete_active_lives(*user_id));
        tx.commit();
    }

    json present = json::array();
    if (stamina_spent && user.has_value()) present.push_back(user_data::data_object("User", *user));
    if (live_master_id && (existing != nullptr || score_counts)) {
        json live_row = json::object();
        live_row["userId"] = *user_id;
        live_row["id"] = live_id;
        live_row["liveMasterId"] = live_master_id;
        live_row["timesCompleted"] = times;
        live_row["achievementRate"] = best_rate;
        live_row["notationRate"] = notation_rate;
        live_row["clearLamp"] = best_lamp;
        live_row["status"] = live_status;
        live_row["rateGrade"] = best_grade;
        present.push_back(user_data::data_object("Live", live_row));
    }

    if (music_unlock::affects_unlocks(live_master_id)) {
        std::vector<nlohmann::json> changed = music_unlock::apply_unlocks(
            *user_id, music_unlock::stella_unlocked_by(
                          live_master_id, is_cleared,
                          live_result::good_or_worse_count(base_blocks)));
        for (const nlohmann::json& music : changed)
            present.push_back(user_data::data_object("Music", music));
    }

    std::vector<json> live_drops;
    if (!_is_long_version(live_master_id)) {
        long long setting_id =
            active.has_value() ? active->at("liveSettingMasterId").get<long long>() : 0;
        long long star_act_count = star_blocks.is_array() ? static_cast<long long>(star_blocks.size()) : 0;
        std::vector<json> frames =
            live_drops::resolve_frames(setting_id, stamina_spent, score, star_act_count, this_rate);
        live_drops = live_drops::grant_frames(*user_id, frames);
    }

    std::pair<double, double> lr =
        live_rate::chart_live_rate_result(live_master_id, effective_rate, prev_rate);
    json live_rate_result = json::object();
    live_rate_result["best_ever"] = lr.first;
    live_rate_result["this_time"] = lr.second;
    std::vector<double> before_notations;
    for (const db::json& r : lives) before_notations.push_back(r.at("notationRate").get<double>());
    double total_before = live_rate::total_of_live_rates(before_notations);
    std::vector<double> after_notations;
    for (const db::json& r : lives)
        if (r.at("liveMasterId").get<long long>() != live_master_id)
            after_notations.push_back(r.at("notationRate").get<double>());
    if (live_master_id && (existing != nullptr || score_counts))
        after_notations.push_back(notation_rate);
    double total_after = live_rate::total_of_live_rates(after_notations);
    if (total_after != total_before) db::execute(update_player_rate(*user_id, total_after));

    json sp_rate_update_result = nullptr;
    std::optional<int> this_points =
        rating_counts ? live_rate::olivier_sp_rate_points(
                            live_master_id, this_rate, new_lamp,
                            live_result::non_perfect_star_count(base_blocks))
                      : std::nullopt;
    if (this_points.has_value()) {
        std::vector<db::json> sp_rows = db::fetch(get_sp_rates(*user_id));
        const db::json* existing_sp = nullptr;
        for (const db::json& r : sp_rows) {
            if (r.at("liveMasterId").get<long long>() == live_master_id) {
                existing_sp = &r;
                break;
            }
        }
        long long before_best = existing_sp != nullptr ? existing_sp->at("point").get<long long>() : 0;
        long long before_total = 0;
        for (const db::json& r : sp_rows) before_total += r.at("point").get<long long>();
        long long new_best = std::max<long long>(before_best, *this_points);
        long long after_total = before_total - before_best + new_best;
        long long sp_id;
        if (existing_sp != nullptr) {
            sp_id = existing_sp->at("id").get<long long>();
            if (new_best != before_best)
                db::execute(update_sp_rate_point(*user_id, sp_id, new_best));
        } else {
            sp_id = 0;
            for (const db::json& r : sp_rows) sp_id = std::max<long long>(sp_id, r.at("id").get<long long>());
            sp_id += 1;
            json row = json::object();
            row["id"] = sp_id;
            row["liveMasterId"] = live_master_id;
            row["point"] = new_best;
            db::execute(upsert_sp_rate(*user_id, row));
        }
        sp_rate_update_result = json::object();
        sp_rate_update_result["best_ever"] = before_best;
        sp_rate_update_result["this_time"] = *this_points;
        sp_rate_update_result["best_ever_total"] = before_total;
        sp_rate_update_result["this_time_total"] = after_total;
        json sp_row = json::object();
        sp_row["userId"] = *user_id;
        sp_row["id"] = sp_id;
        sp_row["liveMasterId"] = live_master_id;
        sp_row["point"] = new_best;
        present.push_back(user_data::data_object("SpRate", sp_row));
    }

    std::set<std::string> refresh;
    if (!live_drops.empty()) {
        for (const json& d : live_drops) {
            std::optional<std::string> pt =
                things::present_type(d.at("received_thing").at("type").get<long long>());
            if (pt.has_value()) refresh.insert(*pt);
        }
    }
    if (total_after != total_before) refresh.insert("UserProfile");
    if (!refresh.empty()) {
        std::vector<user_data::PresentSpec> specs(refresh.begin(), refresh.end());
        json extra = user_data::build_present(*user_id, specs);
        for (const json& e : extra) present.push_back(e);
    }

    long long result_lamp = score_counts ? new_lamp : before_lamp;
    double display_rate = score_counts ? this_rate : prev_rate;

    json rate_result = json::object();
    json ach_result = json::object();
    ach_result["best_ever"] = round4(prev_rate);
    ach_result["this_time"] = round4(display_rate);
    rate_result["achievement_rate_result"] = ach_result;
    rate_result["live_rate_result"] = live_rate_result;
    rate_result["total_rate_before"] = total_before;
    rate_result["total_rate_after"] = total_after;

    // TODO: calculate player rank pts
    json player_rank_point_result = json::object();
    player_rank_point_result["rank_before"] = (*user).at("playerRank");
    player_rank_point_result["rank_after"] = (*user).at("playerRank");
    player_rank_point_result["rank_point_before"] = (*user).at("currentRankPoint");
    player_rank_point_result["rank_point_after"] = (*user).at("currentRankPoint");
    player_rank_point_result["rank_point_acquired"] = 0;
    player_rank_point_result["stamina_before"] = (*user).at("currentStamina");

    json result = json::object();
    result["clear_lamp"] = result_lamp;
    result["before_clear_lamp"] = before_lamp;
    result["rate_grade"] = live_result::rate_grade(display_rate);
    result["is_high_score"] = is_high_score;
    result["achievement_rate_average"] = 0.0;  // TODO: add global average acc
    result["rate_result"] = rate_result;
    result["sp_rate_update_result"] = sp_rate_update_result;
    result["player_rank_point_result"] = player_rank_point_result;
    result["live_drop_things"] = live_drops;
    result["league_rewards"] = json::array();                     // TODO: league-mode finish rewards
    result["audition_rewards"] = json::array();                   // TODO: audition finish rewards
    result["story_event_rewards"] = json::array();                // TODO: story-event finish rewards
    result["accessory_auto_sell_convert_things"] = json::array();  // TODO: accessories auto-sold to items on drop

    pipeline::respond(res, "FinishLiveResult", result, json::array(), present);
}

void lives_retire(const httplib::Request& req, httplib::Response& res) {
    std::optional<long long> user_id = user_data::current_user_id(req);
    if (user_id.has_value()) db::execute(delete_active_lives(*user_id));
    json result = json::object();
    result["is_success"] = true;
    pipeline::respond(res, "BooleanResult", result);
}

void lives_start(const httplib::Request& req, httplib::Response& res) {
    std::optional<long long> user_id = user_data::current_user_id(req);
    json payload = pipeline::read_request(req, "StartLivePayload");
    json present = json::array();
    json unit = json::object();
    if (user_id.has_value() && !payload.is_null()) {
        std::optional<db::json> user = db::fetchrow(get_users(*user_id));
        long long live_master_id = pint(payload, "live_master_id");
        long long party_id = pint(payload, "party_id");
        long long live_setting_master_id = pint(payload, "live_setting_master_id");
        long long stamina_cost =
            payload.value("use_stamina", false) && !_is_long_version(live_master_id)
                ? _stamina_cost(live_master_id, pint(payload, "stamina_consumption_ratio"))
                : 0;
        db::execute(delete_active_lives(*user_id));
        std::pair<json, long long> built = live::build_live_unit(*user_id, party_id, live_master_id);
        unit = built.first;
        long long live_id = built.second;
        db::execute(create_active_live(*user_id, live_id, live_master_id, party_id,
                                       live_setting_master_id, false,
                                       payload.value("is_auto_play", false), stamina_cost));
        if (user.has_value()) present.push_back(user_data::data_object("User", *user));
    }
    pipeline::respond(res, "LiveUnit", unit, json::array(), present);
}

void lives_start_multi_live(const httplib::Request& req, httplib::Response& res) {
    std::optional<long long> user_id = user_data::current_user_id(req);
    json payload = pipeline::read_request(req, "StartMultiLivePayload");
    json present = json::array();
    json unit = json::object();
    if (user_id.has_value() && !payload.is_null()) {
        std::optional<db::json> user = db::fetchrow(get_users(*user_id));
        long long live_master_id = pint(payload, "live_master_id");
        long long stamina_cost =
            user.has_value() && payload.value("use_stamina", false) && !_is_long_version(live_master_id)
                ? _stamina_cost(live_master_id, pint(payload, "stamina_consumption_ratio"))
                : 0;
        long long party_id = pint(payload, "party_id");
        if (!party_id) {
            std::vector<db::json> parties = db::fetch(get_partys(*user_id));
            party_id = !parties.empty() ? parties[0].at("id").get<long long>() : 1;
        }
        long long live_setting_master_id = 11;
        db::execute(delete_active_lives(*user_id));
        std::pair<json, long long> built = live::build_live_unit(*user_id, party_id, live_master_id);
        unit = built.first;
        long long live_id = built.second;
        db::execute(create_active_live(*user_id, live_id, live_master_id, party_id,
                                       live_setting_master_id, false, false, stamina_cost));
    }
    pipeline::respond(res, "LiveUnit", unit, json::array(), present);
}

void lives_edit_bookmark(const httplib::Request& req, httplib::Response& res) {
    std::optional<long long> user_id = user_data::current_user_id(req);
    json payload = pipeline::read_request(req, "EditBookmarkPayload");
    long long music_id = payload.is_null() ? 0 : pint(payload, "music_master_id");
    if (!user_id.has_value() || payload.is_null() || music_id <= 0) {
        pipeline::respond(res, "BooleanResult", json::object());
        return;
    }
    long long flag = pint(payload, "bookmark_flag");
    static const std::unordered_set<long long> music_ids = [] {
        std::unordered_set<long long> s;
        for (const json& row : master_data::table("MusicMaster"))
            s.insert(row.at("id_").get<long long>());
        return s;
    }();
    if (flag < 0 || (flag & ~7LL) || music_ids.find(music_id) == music_ids.end()) {
        pipeline::respond(res, "BooleanResult", json::object());
        return;
    }
    bool existed = false;
    {
        auto tx = db::transaction();
        for (const db::json& r : db::fetch(get_music_bookmarks(*user_id))) {
            if (r.at("musicMasterId").get<long long>() == music_id) {
                existed = true;
                break;
            }
        }
        db::execute(db::ExecutableQuery(
            "DELETE FROM \"music_bookmark\" WHERE \"userId\" = $1 AND \"musicMasterId\" = $2",
            *user_id, music_id));
        if (flag) {
            json row = json::object();
            row["musicMasterId"] = music_id;
            row["musicBookmarkFlag"] = flag;
            db::execute(upsert_music_bookmark(*user_id, row));
        }
        tx.commit();
    }
    json result = json::object();
    result["is_success"] = true;
    if (!existed && !flag) {
        pipeline::respond(res, "BooleanResult", result);
        return;
    }
    json bookmark = json::object();
    bookmark["userId"] = *user_id;
    bookmark["musicMasterId"] = music_id;
    bookmark["musicBookmarkFlag"] = flag;
    pipeline::respond(res, "BooleanResult", result, json::array(),
                      json::array({user_data::data_object("MusicBookmark", bookmark)}));
}

void register_lives(httplib::Server& svr) {
    svr.Post("/api/Lives/CalculateLessonTimingEvents",
             [](const httplib::Request& req, httplib::Response& res) {
                 pipeline::read_request(req, "CalculateLessonTimeEventPayload");
                 pipeline::respond(res, "LiveTimeEvent", json::object());
             });

    svr.Post("/api/Lives/CalculateTimingEvents",
             [](const httplib::Request& req, httplib::Response& res) {
                 std::optional<long long> user_id = user_data::current_user_id(req);
                 json payload = pipeline::read_request(req, "CalculateTimeEventPayload");
                 json lte = json::object();
                 if (user_id.has_value() && !payload.is_null()) {
                     std::optional<long long> sense;
                     auto it = payload.find("sense_notation_master_id");
                     if (it != payload.end() && !it->is_null()) sense = it->get<long long>();
                     lte = live::build_live_time_event(*user_id, pint(payload, "party_id"),
                                                       pint(payload, "music_master_id"), sense);
                 }
                 pipeline::respond(res, "LiveTimeEvent", lte);
             });

    svr.Post("/api/Lives/Music/EditBookmark", lives_edit_bookmark);

    svr.Post("/api/Lives/FinishAndValidate", lives_finish_and_validate);

    svr.Post("/api/Lives/FinishAnotherNotationLive",
             [](const httplib::Request& req, httplib::Response& res) {
                 pipeline::read_request(req, "FinishAnotherNotationLivePayload");
                 pipeline::respond(res, "FinishLiveResult", json::object());
             });

    svr.Post("/api/Lives/GetCourseCircleRanking/:mMusicCourseId",
             [](const httplib::Request&, httplib::Response& res) {
                 pipeline::respond(res, "", json::array());
             });

    svr.Post("/api/Lives/GetCourseFriendRanking/:mMusicCourseId",
             [](const httplib::Request&, httplib::Response& res) {
                 pipeline::respond(res, "", json::array());
             });

    svr.Post("/api/Lives/GetCourseNearRanking/:mMusicCourseId",
             [](const httplib::Request&, httplib::Response& res) {
                 pipeline::respond(res, "", json::array());
             });

    svr.Post("/api/Lives/GetCourseTopRanking/:mMusicCourseId",
             [](const httplib::Request&, httplib::Response& res) {
                 pipeline::respond(res, "", json::array());
             });

    svr.Get("/api/Lives/GetMultiLiveInformation/:multiLiveId",
            [](const httplib::Request&, httplib::Response& res) {
                pipeline::respond(res, "MultiLiveInformation", json::object());
            });

    svr.Post("/api/Lives/MatchingGhostLive",
             [](const httplib::Request&, httplib::Response& res) {
                 pipeline::respond(res, "MatchingGhostLiveResult", json::object());
             });

    svr.Post("/api/Lives/ReadConcertTips",
             [](const httplib::Request&, httplib::Response& res) {
                 pipeline::respond(res, "BooleanResult", json::object());
             });

    svr.Post("/api/Lives/ReceiveTeamChallengeRewards",
             [](const httplib::Request&, httplib::Response& res) {
                 pipeline::respond(res, "", json::array());
             });

    svr.Post("/api/Lives/Retire", lives_retire);

    svr.Post("/api/Lives/SelectMusicCourseRandomMusic",
             [](const httplib::Request& req, httplib::Response& res) {
                 pipeline::read_request(req, "SelectMusicCourseRandomMusicPayload");
                 pipeline::respond(res, "MusicCourseRandomSelectResult", json::object());
             });

    svr.Post("/api/Lives/Start", lives_start);

    svr.Post("/api/Lives/StartBonusLive", [](const httplib::Request& req, httplib::Response& res) {
        pipeline::read_request(req, "StartLivePayload");
        pipeline::respond(res, "LiveUnit", json::object());
    });

    svr.Post("/api/Lives/StartConcert", [](const httplib::Request& req, httplib::Response& res) {
        pipeline::read_request(req, "StartLivePayload");
        pipeline::respond(res, "LiveUnit", json::object());
    });

    svr.Post("/api/Lives/StartGhostLive", [](const httplib::Request& req, httplib::Response& res) {
        pipeline::read_request(req, "StartLivePayload");
        pipeline::respond(res, "LiveUnit", json::object());
    });

    svr.Post("/api/Lives/StartLesson", [](const httplib::Request& req, httplib::Response& res) {
        pipeline::read_request(req, "StartLessonPayload");
        pipeline::respond(res, "LiveUnit", json::object());
    });

    svr.Post("/api/Lives/StartMultiLive", lives_start_multi_live);

    svr.Post("/api/Lives/StartMultiRoomLive",
             [](const httplib::Request& req, httplib::Response& res) {
                 pipeline::read_request(req, "StartMultiRoomLivePayload");
                 pipeline::respond(res, "LiveUnit", json::object());
             });

    svr.Post("/api/Lives/StartMusicCourseLive",
             [](const httplib::Request& req, httplib::Response& res) {
                 pipeline::read_request(req, "StartLivePayload");
                 pipeline::respond(res, "LiveUnit", json::object());
             });

    svr.Post("/api/Lives/StartTournament", [](const httplib::Request& req, httplib::Response& res) {
        pipeline::read_request(req, "StartTournamentPayload");
        pipeline::respond(res, "LiveUnit", json::object());
    });

    svr.Post("/api/Lives/StartTrialPartyEventStage",
             [](const httplib::Request& req, httplib::Response& res) {
                 pipeline::read_request(req, "StartLivePayload");
                 pipeline::respond(res, "LiveUnit", json::object());
             });

    svr.Post("/api/Lives/StartTripleCastLive",
             [](const httplib::Request& req, httplib::Response& res) {
                 pipeline::read_request(req, "StartTripleCastLivePayload");
                 pipeline::respond(res, "StartTripleCastLiveResult", json::object());
             });

    svr.Post("/api/Lives/UpdateClearLamps/:multiLiveId",
             [](const httplib::Request&, httplib::Response& res) {
                 pipeline::respond(res, "UpdateClearLampResult", json::object());
             });
}

}
