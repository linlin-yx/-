#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "db/mysql_client.h"

struct BizStatsRow {
    std::string func_id;          // 4 chars (or "ALL0")
    uint64_t req_cnt = 0;
    uint64_t resp_cnt = 0;
    uint64_t ok_cnt = 0;
    uint64_t fail_cnt = 0;
    uint64_t total_cost_ms = 0;
    uint64_t db_err_cnt = 0;
    uint64_t login_ok_cnt = 0;

    // 仅 global(ALL0) 使用
    uint64_t active_conns_sum = 0;
    uint64_t active_conns_max = 0;
    uint64_t tick_cnt = 0;
};

class BizStatsDao {
public:
    // minute_ts: "YYYY-MM-DD HH:MM:00"
    static bool UpsertMinute(MysqlClient& db, const std::string& minute_ts,
        const std::vector<BizStatsRow>& rows);

    // day: "YYYY-MM-DD"
    static bool UpsertDaily(MysqlClient& db, const std::string& day,
        const std::vector<BizStatsRow>& rows);
};
