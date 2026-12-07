#include "routes/friend_invitation.h"

#include "headers.h"
#include "wire.h"

namespace routes {

namespace {

void set_result(httplib::Response& res, const char* result_name, const wire::json& result) {
    res.set_content(wire::common_response(result_name, result), "application/vnd.msgpack");
    for (const auto& h : headers::response_headers()) res.set_header(h.first, h.second);
}

}

void register_friend_invitation(httplib::Server& svr) {
    svr.Post("/api/FriendInvitation/Input", [](const httplib::Request&, httplib::Response& res) {
        set_result(res, "BooleanResult", wire::json::object());
    });

    svr.Get("/api/FriendInvitation/Check", [](const httplib::Request&, httplib::Response& res) {
        set_result(res, "FriendInvitationUserInfoResult", wire::json::object());
    });

    svr.Post("/api/FriendInvitation/Receive", [](const httplib::Request& req, httplib::Response& res) {
        wire::read_request(req.body, "FriendInvitationMissionPayload");
        set_result(res, "ReceivedThing", wire::json::array({wire::json::object()}));
    });

    svr.Post("/api/FriendInvitation/Update", [](const httplib::Request&, httplib::Response& res) {
        set_result(res, "BooleanResult", wire::json::object());
    });
}

}
