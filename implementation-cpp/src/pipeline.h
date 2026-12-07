#pragma once
#include "httplib_config.h"
#include "wire.h"

namespace pipeline {

using json = wire::json;

json read_request(const httplib::Request& req, const char* name = nullptr);

json read_request_list(const httplib::Request& req, const char* name);

json fault(const std::string& error_code, const std::string& message = "",
           const std::string& stack_trace = "");

json deleted(const std::string& type_name, long long id);

void respond(httplib::Response& res, const char* result_name, const json& result,
             const json& faults = json::array(), const json& present = json::array(),
             const json& deleted = json::array(), const json& notifications = json::array());

void respond_union_result(httplib::Response& res, const json& result,
                          const json& faults = json::array(), const json& present = json::array(),
                          const json& deleted = json::array(), const json& notifications = json::array());

void raw_response(httplib::Response& res, const char* result_name, const json& result);

}
