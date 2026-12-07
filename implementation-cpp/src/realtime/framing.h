#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace realtime::framing {

extern const std::string MARKER_PAYLOAD;

std::vector<std::string> drain_grpc_frames(std::string& buf);
std::string wrap_grpc_frame(const std::string& payload);

enum class Kind { Unknown, Request, FireAndForget, Heartbeat, Error };

struct Message {
    Kind kind = Kind::Unknown;
    bool has_message_id = false;
    int64_t message_id = 0;
    int32_t method_id = 0;
    bool has_heartbeat_time = false;
    int64_t heartbeat_time = 0;
};

Message read_message(const std::string& payload);

std::string write_response_nil(int64_t message_id, int32_t method_id);
std::string write_error(int64_t message_id, int status, const std::string& detail,
                        const std::string& message = "");
std::string write_broadcast_nil(int32_t method_id);
std::string write_broadcast_int_pair(int32_t method_id, int64_t a, int64_t b);
std::string write_client_heartbeat_response(int64_t client_time);

}
