#pragma once
#include "../httplib_config.h"

namespace routes {

void register_lives(httplib::Server& svr);

void lives_start(const httplib::Request& req, httplib::Response& res);
void lives_start_multi_live(const httplib::Request& req, httplib::Response& res);
void lives_finish_and_validate(const httplib::Request& req, httplib::Response& res);
void lives_retire(const httplib::Request& req, httplib::Response& res);

}
