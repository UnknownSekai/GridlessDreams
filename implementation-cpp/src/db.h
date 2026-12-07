#pragma once
#include "sqlite3.h"
#include "json.hpp"
#include <cstdint>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace db {

using json = nlohmann::json;

static constexpr int DB_VERSION = 3;

struct ExecutableQuery {
    std::string sql;
    std::vector<json> args;

    ExecutableQuery() = default;

    template <typename... Args>
    explicit ExecutableQuery(std::string s, Args&&... a)
        : sql(std::move(s)), args{json(std::forward<Args>(a))...} {}
};

struct SelectQuery {
    std::string sql;
    std::vector<json> args;
    const char* model = nullptr;

    SelectQuery() = default;

    template <typename... Args>
    SelectQuery(const char* m, std::string s, Args&&... a)
        : sql(std::move(s)), args{json(std::forward<Args>(a))...}, model(m) {}
};

bool init(const std::string& path);
sqlite3* get();
void close();

long long next_sequence(const std::string& name);

std::string execute(const ExecutableQuery& q);
void execute_batch(const std::string& sql, const std::vector<std::vector<json>>& args_seq);
std::vector<std::string> execute_all(const std::vector<ExecutableQuery>& queries);
std::vector<json> fetch(const SelectQuery& q);
std::optional<json> fetchrow(const SelectQuery& q);

class Transaction {
public:
    Transaction();
    Transaction(Transaction&& o) noexcept;
    ~Transaction();
    Transaction(const Transaction&) = delete;
    Transaction& operator=(const Transaction&) = delete;
    Transaction& operator=(Transaction&&) = delete;
    void commit();
    void rollback();

private:
    std::unique_lock<std::recursive_mutex> lock_;
    int depth_ = -1;
    bool active_ = false;
};

inline Transaction transaction() { return Transaction(); }

std::string composite_update_or_insert(const ExecutableQuery& update_q,
                                       const ExecutableQuery& insert_q);

std::vector<std::string> composite_exec(const std::vector<ExecutableQuery>& queries);

std::vector<json> composite_upsert_returning(const SelectQuery& update_sel,
                                             const SelectQuery& insert_sel);

}
