#pragma once
#include <string>

namespace password {

std::string hash_password(const std::string& password);

bool verify_password(const std::string& password, const std::string& password_hash);

bool needs_rehash(const std::string& password_hash);

}
