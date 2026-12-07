#pragma once
#include <nlohmann/json.hpp>
#include <msgpack.hpp>
#include <string>

namespace wire {

using json = nlohmann::ordered_json;

static constexpr long long DATETIME_MIN_SECONDS = -62135596800LL;

struct FieldSpec;
struct ModelSpec;

const ModelSpec* find_model(const char* name);

std::string pack(const char* name, const json& value);

void to_wire(msgpack::packer<msgpack::sbuffer>& pk, const char* name, const json& value);

json from_array(const char* name, const msgpack::object& o);

msgpack::object_handle unpack_raw(const std::string& body);

json read_request(const std::string& body, const char* name);

std::string common_response(const char* result_name, const json& result, const json& faults = json::array(),
                            const json& present = json::array(), const json& deleted = json::array(),
                            const json& notifications = json::array());

std::string common_response_union_result(const json& result, const json& faults = json::array(),
                                         const json& present = json::array(), const json& deleted = json::array(),
                                         const json& notifications = json::array());

json union_entry(long long key, const char* name, const json& value);

}
