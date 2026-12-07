#include "environment.h"

#include <optional>
#include <string>

#include "../config.h"
#include "../headers.h"
#include "../helpers/environment.h"
#include "../wire.h"

namespace routes {

namespace {

using wire::json;

void send(httplib::Response& res, const std::string& body) {
    res.set_content(body, "application/vnd.msgpack");
    for (const auto& h : headers::response_headers()) res.set_header(h.first, h.second);
}

}

void register_environment(httplib::Server& svr) {
    svr.Post("/api/Environment", [](const httplib::Request& req, httplib::Response& res) {
        std::optional<std::string> application_version;
        if (req.has_param("applicationVersion")) application_version = req.get_param_value("applicationVersion");
        std::optional<long long> game_version;
        if (req.has_param("gameVersion")) game_version = std::stoll(req.get_param_value("gameVersion"));
        (void)game_version;

        if (!application_version.has_value() || *application_version != config::get_str("server_version")) {
            send(res, wire::common_response("EnvironmentResult", json::object()));
            return;
        }
        send(res, wire::common_response("EnvironmentResult", environment::environment()));
    });

    svr.Get("/api/Environment/Ping", [](const httplib::Request&, httplib::Response& res) {
        json result = json::object();
        result["is_success"] = true;
        send(res, wire::common_response("BooleanResult", result));
    });
}

}
