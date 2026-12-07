#pragma once
#include "httplib_config.h"

namespace routes {

void register_data(httplib::Server& svr);

void register_master_data_blob(httplib::Server& svr);

}
