#pragma once
#include <cstdint>
#include <functional>
#include <string>

#include "framing.h"

namespace realtime {

struct HubSession {
    std::string hub;
    int64_t user_id = -1;
    bool closed = false;
    std::function<void(const std::string&)> send;

    void send_payload(const std::string& msgpack_payload);
    void respond_nil(int64_t message_id, int32_t method_id);
    void send_error(int64_t message_id, int status, const std::string& detail);
    void broadcast_nil(const char* method_name);
    void broadcast_int_pair(const char* method_name, int64_t a, int64_t b);
};

void on_client_message(HubSession& session, const framing::Message& msg);

void registry_register(HubSession* session);
void registry_unregister(HubSession* session);

}
