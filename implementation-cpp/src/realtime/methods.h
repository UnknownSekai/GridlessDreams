#pragma once
#include <cstdint>
#include <string>

namespace realtime::methods {

constexpr int32_t CONNECT_METHOD_ID = 0;

int32_t fnv1a32(const std::string& name);

const char* hub_for_path(const std::string& path);

const char* method_name(int32_t id, const char* hub);

bool method_id(const std::string& name, const char* hub, int32_t& out);

}
