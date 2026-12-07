#pragma once
#include <nlohmann/json.hpp>

#include <string>
#include <vector>

namespace master_data {

using json = nlohmann::ordered_json;

void load();

const std::vector<json>& table(const std::string& header_name);

json manifest();

const std::string* db_blob();

}
