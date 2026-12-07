#include "httplib_config.h"
#include "config.h"
#include "db.h"
#include "master_data.h"
#include "routes.h"
#include "platform.h"
#include "helpers/things.h"

void realtime_server_init();

#include <exception>
#include <string>
#include <thread>

#include <unistd.h>

#include "log.h"

static constexpr int SERVER_PORT = 39046;

static const char* const PRESERVATION_TABLES[] = {
    "CREATE TABLE IF NOT EXISTS preservation_live_context ("
    "\"userId\" bigint PRIMARY KEY REFERENCES accounts(\"userId\") ON DELETE CASCADE, "
    "mode text NOT NULL, \"masterId\" integer NOT NULL, "
    "extra jsonb NOT NULL DEFAULT '{}')",
    "CREATE TABLE IF NOT EXISTS preservation_course_run ("
    "\"userId\" bigint PRIMARY KEY REFERENCES accounts(\"userId\") ON DELETE CASCADE, "
    "data jsonb NOT NULL)",
    "ALTER TABLE active_live ADD COLUMN \"isAutoPlay\" BOOLEAN NOT NULL DEFAULT false",
    "ALTER TABLE active_live ADD COLUMN \"staminaCost\" INTEGER NOT NULL DEFAULT 0",
};

static void mount_asset_portions() {
    platform::try_open_zip();
    LOG("Asset portions %s", platform::zip_ready() ? "mounted" : "not present yet");
}

static void server_thread() {
#ifdef __ANDROID__
    platform::init_android();
#endif
    mount_asset_portions();

    LOG("Loading config + master data...");
    config::load();
    constants::load();
    master_data::load();

    LOG("Initializing database...");
    std::string db_path = platform::get_writable_dir() + "/offline.db";
    if (db::init(db_path)) {
        for (const char* sql : PRESERVATION_TABLES) {
            try {
                db::execute(db::ExecutableQuery(sql));
            } catch (const std::exception& e) {
                LOG("Preservation statement skipped: %s", e.what());
            }
        }
        int repaired = 0;
        {
            auto tx = db::transaction();
            repaired = things::repair_dual_cards();
            tx.commit();
        }
        if (repaired) LOG("Linked the second idol on %d dual-idol card(s)", repaired);
        std::string cleared = db::execute(db::ExecutableQuery(
            "DELETE FROM \"live\" WHERE \"clearLamp\" = 0 AND \"achievementRate\" = 0"));
        if (!cleared.empty() && cleared != "DELETE 0")
            LOG("Removed empty live records (%s)", cleared.c_str());
        LOG("Database ready at %s", db_path.c_str());
    } else {
        LOG("DB init failed at %s -- continuing without persistence", db_path.c_str());
    }

    std::thread(realtime_server_init).detach();

    LOG("Starting HTTP server...");
    httplib::Server svr;
    routes::setup(svr);

    svr.set_pre_routing_handler([](const httplib::Request& req, httplib::Response&) {
        LOG("[req] %s %s", req.method.c_str(), req.target.c_str());
        return httplib::Server::HandlerResponse::Unhandled;
    });
    svr.set_logger([](const httplib::Request& req, const httplib::Response& res) {
        LOG("[resp] %s %s (%zuB req) -> %d (%zuB resp)", req.method.c_str(), req.target.c_str(),
            req.body.size(), res.status, res.body.size());
    });
    svr.set_exception_handler([](const httplib::Request& req, httplib::Response& res,
                                 std::exception_ptr ep) {
        std::string msg;
        try {
            std::rethrow_exception(ep);
        } catch (const std::exception& e) {
            msg = e.what();
        } catch (...) {
            msg = "unknown exception";
        }
        LOG("[error] %s %s -> %s", req.method.c_str(), req.target.c_str(), msg.c_str());
        res.status = 500;
    });

    LOG("Listening on http://127.0.0.1:%d", SERVER_PORT);
    svr.listen("127.0.0.1", SERVER_PORT);
}

__attribute__((constructor))
static void entry() {
    LOG("Library loaded");
    std::thread(server_thread).detach();
}
