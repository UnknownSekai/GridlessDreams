#pragma once
#include <cstddef>
#include <map>
#include <string>

namespace mastermemory {

static constexpr int LZ4_BLOCK = 99;
static constexpr size_t COMPRESS_MIN = 64;

std::string pack(const std::map<std::string, std::string>& tables);

std::map<std::string, std::string> unpack(const std::string& db);

}
