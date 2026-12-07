#include "hub.h"

#include <cstring>
#include <mutex>
#include <unordered_set>

#include "methods.h"

#include "log.h"

namespace realtime {

static constexpr int GRPC_UNIMPLEMENTED = 12;
static constexpr int GRPC_UNAUTHENTICATED = 16;

void HubSession::send_payload(const std::string& p) {
    if (!closed && send) send(p);
}

void HubSession::respond_nil(int64_t message_id, int32_t method_id) {
    send_payload(framing::write_response_nil(message_id, method_id));
}

void HubSession::send_error(int64_t message_id, int status, const std::string& detail) {
    send_payload(framing::write_error(message_id, status, detail, ""));
}

void HubSession::broadcast_nil(const char* method_name) {
    int32_t id;
    if (methods::method_id(method_name, hub.c_str(), id))
        send_payload(framing::write_broadcast_nil(id));
}

void HubSession::broadcast_int_pair(const char* method_name, int64_t a, int64_t b) {
    int32_t id;
    if (methods::method_id(method_name, hub.c_str(), id))
        send_payload(framing::write_broadcast_int_pair(id, a, b));
}

namespace {

bool hub_handle(HubSession& s, const char* method, const framing::Message& msg) {
    if (s.hub == "ICircleHub") {
        if (!std::strcmp(method, "JoinAsync")) {
            s.broadcast_nil("OnJoin");
            s.broadcast_int_pair("OnReceiveReadChat", 0, 0);
            if (msg.has_message_id) s.respond_nil(msg.message_id, msg.method_id);
            LOG("[rt] circle session joined by user %lld", (long long)s.user_id);
            return true;
        }
        return false;
    }
    if (s.hub == "ICommonHub") {
        if (!std::strcmp(method, "JoinAsync")) {
            s.broadcast_nil("OnJoin");
            if (msg.has_message_id) s.respond_nil(msg.message_id, msg.method_id);
            LOG("[rt] common session joined by user %lld", (long long)s.user_id);
            return true;
        }
        return false;
    }
    return false;
}

}

void on_client_message(HubSession& s, const framing::Message& msg) {
    using K = framing::Kind;

    if (msg.kind == K::Heartbeat) {
        s.send_payload(framing::write_client_heartbeat_response(
            msg.has_heartbeat_time ? msg.heartbeat_time : 0));
        return;
    }

    if (msg.method_id == methods::CONNECT_METHOD_ID &&
        (msg.kind == K::FireAndForget || !msg.has_message_id)) {
        LOG("[rt] hub stream connected (%s)", s.hub.c_str());
        return;
    }

    if (s.closed || s.user_id < 0) {
        if (msg.has_message_id)
            s.send_error(msg.message_id, GRPC_UNAUTHENTICATED, "invalid or missing session token");
        return;
    }

    const char* name = methods::method_name(msg.method_id, s.hub.c_str());
    if (!name) {
        if (msg.has_message_id)
            s.send_error(msg.message_id, GRPC_UNIMPLEMENTED, "unknown method id");
        return;
    }

    if (!hub_handle(s, name, msg) && msg.has_message_id)
        s.send_error(msg.message_id, GRPC_UNIMPLEMENTED, "unhandled method");
}

namespace {
std::mutex g_reg_mu;
std::unordered_set<HubSession*> g_sessions;
}

void registry_register(HubSession* s) {
    std::lock_guard<std::mutex> lk(g_reg_mu);
    g_sessions.insert(s);
}

void registry_unregister(HubSession* s) {
    std::lock_guard<std::mutex> lk(g_reg_mu);
    g_sessions.erase(s);
}

}
