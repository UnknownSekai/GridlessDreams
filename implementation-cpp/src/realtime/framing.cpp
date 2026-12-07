#include "framing.h"

#include <msgpack.hpp>

namespace realtime::framing {

const std::string MARKER_PAYLOAD = std::string("\x93\xFF\x00\x0C", 4);

std::vector<std::string> drain_grpc_frames(std::string& buf) {
    std::vector<std::string> out;
    size_t off = 0;
    const size_t n = buf.size();
    while (off + 5 <= n) {
        uint32_t len = ((uint32_t)(uint8_t)buf[off + 1] << 24) |
                       ((uint32_t)(uint8_t)buf[off + 2] << 16) |
                       ((uint32_t)(uint8_t)buf[off + 3] << 8) |
                       ((uint32_t)(uint8_t)buf[off + 4]);
        if (off + 5 + len > n) break;
        out.emplace_back(buf.substr(off + 5, len));
        off += 5 + len;
    }
    if (off) buf.erase(0, off);
    return out;
}

std::string wrap_grpc_frame(const std::string& payload) {
    std::string out;
    out.reserve(5 + payload.size());
    uint32_t len = (uint32_t)payload.size();
    out.push_back((char)0);
    out.push_back((char)((len >> 24) & 0xFF));
    out.push_back((char)((len >> 16) & 0xFF));
    out.push_back((char)((len >> 8) & 0xFF));
    out.push_back((char)(len & 0xFF));
    out.append(payload);
    return out;
}

namespace {
bool is_int(const msgpack::object& o) {
    return o.type == msgpack::type::POSITIVE_INTEGER || o.type == msgpack::type::NEGATIVE_INTEGER;
}
std::string to_string(const msgpack::sbuffer& sb) {
    return std::string(sb.data(), sb.size());
}
}

Message read_message(const std::string& payload) {
    Message m;
    msgpack::object_handle oh;
    try {
        oh = msgpack::unpack(payload.data(), payload.size());
    } catch (...) {
        return m;
    }
    msgpack::object o = oh.get();
    if (o.type != msgpack::type::ARRAY || o.via.array.size == 0) return m;

    const msgpack::object* p = o.via.array.ptr;
    const uint32_t n = o.via.array.size;

    if (n >= 4 && is_int(p[0])) {
        int64_t head = p[0].as<int64_t>();
        if (head == 0x7E || head == 0x7F) {
            m.kind = Kind::Heartbeat;
            for (uint32_t i = 0; i < n; i++) {
                if (p[i].type == msgpack::type::ARRAY && p[i].via.array.size >= 1 &&
                    is_int(p[i].via.array.ptr[0])) {
                    m.heartbeat_time = p[i].via.array.ptr[0].as<int64_t>();
                    m.has_heartbeat_time = true;
                    break;
                }
            }
            return m;
        }
    }

    if (n == 2 && is_int(p[0])) {
        m.kind = Kind::FireAndForget;
        m.method_id = (int32_t)p[0].as<int64_t>();
        return m;
    }
    if (n == 3 && is_int(p[0]) && is_int(p[1])) {
        m.kind = Kind::Request;
        m.has_message_id = true;
        m.message_id = p[0].as<int64_t>();
        m.method_id = (int32_t)p[1].as<int64_t>();
        return m;
    }
    if (n >= 4 && is_int(p[0])) {
        m.kind = Kind::Error;
        m.has_message_id = true;
        m.message_id = p[0].as<int64_t>();
        return m;
    }
    return m;
}

std::string write_response_nil(int64_t message_id, int32_t method_id) {
    msgpack::sbuffer sb;
    msgpack::packer<msgpack::sbuffer> pk(&sb);
    pk.pack_array(3);
    pk.pack(message_id);
    pk.pack(method_id);
    pk.pack_nil();
    return to_string(sb);
}

std::string write_error(int64_t message_id, int status, const std::string& detail,
                        const std::string& message) {
    msgpack::sbuffer sb;
    msgpack::packer<msgpack::sbuffer> pk(&sb);
    pk.pack_array(4);
    pk.pack(message_id);
    pk.pack(status);
    pk.pack(detail);
    pk.pack(message);
    return to_string(sb);
}

std::string write_broadcast_nil(int32_t method_id) {
    msgpack::sbuffer sb;
    msgpack::packer<msgpack::sbuffer> pk(&sb);
    pk.pack_array(2);
    pk.pack(method_id);
    pk.pack_nil();
    return to_string(sb);
}

std::string write_broadcast_int_pair(int32_t method_id, int64_t a, int64_t b) {
    msgpack::sbuffer sb;
    msgpack::packer<msgpack::sbuffer> pk(&sb);
    pk.pack_array(2);
    pk.pack(method_id);
    pk.pack_array(2);
    pk.pack(a);
    pk.pack(b);
    return to_string(sb);
}

std::string write_client_heartbeat_response(int64_t client_time) {
    msgpack::sbuffer sb;
    msgpack::packer<msgpack::sbuffer> pk(&sb);
    pk.pack_array(5);
    pk.pack((int)0x7E);
    pk.pack_nil();
    pk.pack_nil();
    pk.pack_nil();
    pk.pack_array(1);
    pk.pack(client_time);
    return to_string(sb);
}

}
