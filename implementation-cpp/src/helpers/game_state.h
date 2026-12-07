#pragma once
#include "db.h"

#include <cstdint>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace httplib {
struct Request;
}

namespace game_state {

using json = nlohmann::json;
using ojson = nlohmann::ordered_json;

struct Rejected : std::runtime_error {
    explicit Rejected(const std::string& message = "") : std::runtime_error(message) {}
};

struct NotEnough : Rejected {
    explicit NotEnough(const std::string& message = "") : Rejected(message) {}
};

const ojson* master(const std::string& table, long long ident, const std::string& field = "id_");

double f32(double value);

class State {
public:
    explicit State(long long uid);

    std::vector<json>& rows(const std::string& name);
    json* one(const std::string& name, const json& where = json::object());

    static std::string key_field(const std::string& name);

    void update(const std::string& entity, json* row, const json& values);
    json insert(const std::string& entity, json values);

    void pay(const std::map<long long, long long>& costs, long long coin = 0);
    ojson grant(const ojson& things);

    ojson present() const;

    void commit();

    long long uid;
    std::unordered_map<std::string, std::vector<json>> tables;
    std::vector<std::pair<std::pair<std::string, long long>, json>> dirty;

private:
    static const std::unordered_map<std::string, std::string> KEY_FIELD;
    db::Transaction tx_;
};

State transaction(const httplib::Request& request);

void character_progress(State& s, long long base, long long mission_id, long long delta);
void mission_progress(State& s, long long ident, long long delta = 1, bool create = false,
                      std::optional<long long> absolute = std::nullopt);
void costume_owned(State& s, long long base, long long ident);
ojson star_points(State& s, long long base, long long points);
void level_missions(State& s, const ojson& cm, long long delta, long long level);

}
