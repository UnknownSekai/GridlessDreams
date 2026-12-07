#pragma once
#include <map>
#include <string>
#include <unordered_map>

namespace unions {

extern const std::map<int, std::string> IDATA_OBJECT;
extern const std::map<int, std::string> INOTIFICATION_OBJECT;

extern const std::unordered_map<std::string, int> IDATA_OBJECT_KEY;
extern const std::unordered_map<std::string, int> INOTIFICATION_OBJECT_KEY;

}
