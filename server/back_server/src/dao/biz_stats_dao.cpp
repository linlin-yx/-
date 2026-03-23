#include "dao/biz_stats_dao.h"

#include <sstream>

static std::string Fix4(const std::string& s) {
    if (s.size() >= 4) return s.substr(0, 4);
    std::string out = "0000";
    for (size_t i = 0; i < s.size() && i < 4; ++i) out[i] = s[i];
    return out;
}

static bool UpsertCommon(MysqlClient& db,
    const std::string& table,
    const std::string& key_col,
    const std::string& key_val,
    const std::vector<BizStatsRow>& rows,
    bool include_active_cols) {
    if (rows.empty()) return true;

    std::ostringstream oss;
    oss << "INSERT INTO " << table
        << " (" << key_col << ", func_id, req_cnt, resp_cnt, ok_cnt, fail_cnt, total_cost_ms, db_err_cnt, login_ok_cnt";

    if (include_active_cols) {
        oss << ", active_conns_sum, active_conns_max, tick_cnt";
    }
    oss << ") VALUES ";

    for (size_t i = 0; i < rows.size(); ++i) {
        const BizStatsRow& r = rows[i];
        const std::string f4 = Fix4(r.func_id);

        if (i) oss << ",";
        oss << "('" << key_val << "','" << f4 << "',"
            << r.req_cnt << ","
            << r.resp_cnt << ","
            << r.ok_cnt << ","
            << r.fail_cnt << ","
            << r.total_cost_ms << ","
            << r.db_err_cnt << ","
            << r.login_ok_cnt;

        if (include_active_cols) {
            oss << ","
                << r.active_conns_sum << ","
                << r.active_conns_max << ","
                << r.tick_cnt;
        }
        oss << ")";
    }

    oss << " ON DUPLICATE KEY UPDATE "
        << "req_cnt=req_cnt+VALUES(req_cnt),"
        << "resp_cnt=resp_cnt+VALUES(resp_cnt),"
        << "ok_cnt=ok_cnt+VALUES(ok_cnt),"
        << "fail_cnt=fail_cnt+VALUES(fail_cnt),"
        << "total_cost_ms=total_cost_ms+VALUES(total_cost_ms),"
        << "db_err_cnt=db_err_cnt+VALUES(db_err_cnt),"
        << "login_ok_cnt=login_ok_cnt+VALUES(login_ok_cnt)";

    if (include_active_cols) {
        oss << ",active_conns_sum=active_conns_sum+VALUES(active_conns_sum)"
            << ",active_conns_max=GREATEST(active_conns_max, VALUES(active_conns_max))"
            << ",tick_cnt=tick_cnt+VALUES(tick_cnt)";
    }
    oss << ";";

    return db.Exec(oss.str());
}

bool BizStatsDao::UpsertMinute(MysqlClient& db, const std::string& minute_ts,
    const std::vector<BizStatsRow>& rows) {
    return UpsertCommon(db, "biz_stats_minute", "minute_ts", minute_ts, rows, /*include_active_cols=*/true);
}

bool BizStatsDao::UpsertDaily(MysqlClient& db, const std::string& day,
    const std::vector<BizStatsRow>& rows) {
    return UpsertCommon(db, "biz_stats_daily", "day", day, rows, /*include_active_cols=*/false);
}
