#include "routes/items.h"

#include "generated/enums_generated.h"
#include "headers.h"
#include "wire.h"

namespace routes {

namespace {
using wire::json;
}

void register_items(httplib::Server& svr) {
    svr.Post("/api/Items/ExchangeCharacterPiece",
             [](const httplib::Request&, httplib::Response& res) {
                 json result;
                 result["type"] = enums::ThingTypes::Item;
                 res.set_content(wire::common_response("ReceivedThing", result),
                                 "application/vnd.msgpack");
                 for (const auto& h : headers::response_headers()) res.set_header(h.first, h.second);
             });

    svr.Post("/api/Items/UseBuffItem", [](const httplib::Request&, httplib::Response& res) {
        res.set_content(wire::common_response("BooleanResult", json::object()),
                        "application/vnd.msgpack");
        for (const auto& h : headers::response_headers()) res.set_header(h.first, h.second);
    });

    svr.Post("/api/Items/UseStaminaRecoveryItems",
             [](const httplib::Request& req, httplib::Response& res) {
                 wire::read_request(req.body, "UseStaminaRecoveryItemsPayload");
                 res.set_content(wire::common_response("BooleanResult", json::object()),
                                 "application/vnd.msgpack");
                 for (const auto& h : headers::response_headers()) res.set_header(h.first, h.second);
             });
}

}
