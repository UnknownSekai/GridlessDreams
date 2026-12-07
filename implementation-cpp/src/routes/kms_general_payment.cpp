#include "routes/kms_general_payment.h"

#include "generated/enums_generated.h"
#include "headers.h"
#include "wire.h"

namespace routes {

void register_kms_general_payment(httplib::Server& svr) {
    svr.Post("/api/Payments/process/appstore", [](const httplib::Request&, httplib::Response& res) {
        wire::json result = {{"result", enums::ProcessPaymentTransactionResult::Success}};
        res.set_content(wire::common_response("ProcessPaymentResult", result), "application/vnd.msgpack");
        for (const auto& h : headers::response_headers()) res.set_header(h.first, h.second);
    });

    svr.Post("/api/Payments/process/googleplay", [](const httplib::Request&, httplib::Response& res) {
        wire::json result = {{"result", enums::ProcessPaymentTransactionResult::Success}};
        res.set_content(wire::common_response("ProcessPaymentResult", result), "application/vnd.msgpack");
        for (const auto& h : headers::response_headers()) res.set_header(h.first, h.second);
    });
}

}
