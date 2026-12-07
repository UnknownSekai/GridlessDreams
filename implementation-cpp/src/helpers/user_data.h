#pragma once
#include <optional>
#include <string>
#include <vector>

#include "wire.h"

namespace httplib {
struct Request;
}

namespace user_data {

struct PresentSpec {
    std::string name;
    std::optional<std::vector<long long>> ids;

    PresentSpec(const char* n) : name(n) {}
    PresentSpec(std::string n) : name(std::move(n)) {}
    PresentSpec(std::string n, std::vector<long long> i) : name(std::move(n)), ids(std::move(i)) {}
};

std::string _table(const std::string& type_name);

wire::json _to_array(const std::string& type_name, const wire::json& value);

std::optional<long long> current_user_id(const httplib::Request& request);

wire::json data_object(const std::string& type_name, const wire::json& row);

wire::json empty_data_object(const std::string& type_name);

wire::json build_present(std::optional<long long> user_id,
                         const std::vector<PresentSpec>& updated);

wire::json user_data(std::optional<long long> user_id);

}
