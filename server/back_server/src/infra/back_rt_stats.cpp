#include "infra/back_rt_stats.h"

#include <algorithm>
#include <ctime>
#include <iomanip>
#include <sstream>

BackRtStats::BackRtStats() {}

std::string BackRtStats::FixFuncId4(const std::string& s) {
    if (s.size() >= 4) return s.substr(0, 4);
    std::string out = "0000";
    for (size_t i = 0; i < s.size() && i < 4; ++i) out[i] = s[i];
    return out;
}

bool BackRtStats::IsOkErrCode(const std::string& s) {
    // 只要前 4 字符为 "0000" 视为 ok
    if (s.size() < 4) return false;
    return (s[0] == '0' && s[1] == '0' && s[2] == '0' && s[3] == '0');
}

void BackRtStats::OnRequest(const std::string& func_id, int conn_id) {
    d_req_.fetch_add(1, std::memory_order_relaxed);

    const std::string f4 = FixFuncId4(func_id);
    {
        std::lock_guard<std::mutex> lk(mu_);
        FuncDelta& fd = d_funcs_[f4];
        fd.func_id = f4;
        fd.req += 1;

        d_active_conns_.insert(conn_id);
    }
}

void BackRtStats::OnResponse(const std::string& func_id, const std::string& err_code, int cost_ms) {
    d_resp_.fetch_add(1, std::memory_order_relaxed);

    const bool ok = IsOkErrCode(err_code);
    if (ok) d_ok_.fetch_add(1, std::memory_order_relaxed);
    else    d_fail_.fetch_add(1, std::memory_order_relaxed);

    const std::string f4 = FixFuncId4(func_id);

    {
        std::lock_guard<std::mutex> lk(mu_);
        FuncDelta& fd = d_funcs_[f4];
        fd.func_id = f4;
        fd.resp += 1;
        if (ok) fd.ok += 1;
        else fd.fail += 1;

        if (cost_ms > 0) fd.total_cost_ms += (uint64_t)cost_ms;
    }

    // 登录成功次数（先用“成功次数”，不做去重用户）
    if (f4 == "1001" && ok) {
        d_login_ok_.fetch_add(1, std::memory_order_relaxed);
    }
}

void BackRtStats::OnDbError() {
    d_db_err_.fetch_add(1, std::memory_order_relaxed);
}

BackRtStats::DeltaSnapshot BackRtStats::SnapshotAndReset() {
    DeltaSnapshot snap;
    snap.req_total = d_req_.exchange(0, std::memory_order_relaxed);
    snap.resp_total = d_resp_.exchange(0, std::memory_order_relaxed);
    snap.ok_total = d_ok_.exchange(0, std::memory_order_relaxed);
    snap.fail_total = d_fail_.exchange(0, std::memory_order_relaxed);
    snap.db_err_total = d_db_err_.exchange(0, std::memory_order_relaxed);
    snap.login_ok_total = d_login_ok_.exchange(0, std::memory_order_relaxed);

    {
        std::lock_guard<std::mutex> lk(mu_);

        snap.active_conns = (uint64_t)d_active_conns_.size();
        d_active_conns_.clear();

        snap.funcs.reserve(d_funcs_.size());
        for (auto& kv : d_funcs_) {
            const FuncDelta& fd = kv.second;
            // 只输出有变化的 func
            if (fd.req == 0 && fd.resp == 0) continue;
            snap.funcs.push_back(fd);
        }

        // 清空区间 map（保留 key 也行，但这里直接 clear 更干净）
        d_funcs_.clear();
    }

    return snap;
}

std::string BackRtStats::DumpAndResetText(int interval_sec, size_t topn) {
    DeltaSnapshot s = SnapshotAndReset();
    if (s.req_total == 0 && s.resp_total == 0 && s.db_err_total == 0) {
        return std::string(); // 区间内无业务
    }

    // 排序：按 req 降序，其次 resp
    std::sort(s.funcs.begin(), s.funcs.end(),
        [](const FuncDelta& a, const FuncDelta& b) {
            if (a.req != b.req) return a.req > b.req;
            return a.resp > b.resp;
        });

    if (topn > 0 && s.funcs.size() > topn) {
        s.funcs.resize(topn);
    }

    // 时间戳
    std::time_t t = std::time(nullptr);
    std::tm tm{};
#if defined(_WIN32)
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    char ts[32] = { 0 };
    std::strftime(ts, sizeof(ts), "%F %T", &tm);

    std::ostringstream oss;
    oss << "\n===== BACK STATS (last " << interval_sec << "s) @ " << ts << " =====\n";
    oss << "req_total=" << s.req_total
        << " resp_total=" << s.resp_total
        << " ok=" << s.ok_total
        << " fail=" << s.fail_total
        << " db_err=" << s.db_err_total
        << " active_conns=" << s.active_conns
        << " login_ok=" << s.login_ok_total
        << "\n";

    oss << "---------------------------------------------------------------\n";
    oss << std::left
        << std::setw(8) << "func"
        << std::setw(10) << "req"
        << std::setw(10) << "resp"
        << std::setw(10) << "ok"
        << std::setw(10) << "fail"
        << std::setw(10) << "avg_ms"
        << "\n";

    for (const auto& fd : s.funcs) {
        uint64_t avg = 0;
        if (fd.resp > 0) avg = fd.total_cost_ms / fd.resp;

        oss << std::left
            << std::setw(8) << fd.func_id
            << std::setw(10) << fd.req
            << std::setw(10) << fd.resp
            << std::setw(10) << fd.ok
            << std::setw(10) << fd.fail
            << std::setw(10) << avg
            << "\n";
    }

    oss << "===============================================================\n";
    return oss.str();
}



std::string BackRtStats::FormatText(const DeltaSnapshot& s, int interval_sec, size_t topn) {
    if (s.req_total == 0 && s.resp_total == 0 && s.db_err_total == 0) return std::string();

    std::vector<FuncDelta> funcs = s.funcs;
    std::sort(funcs.begin(), funcs.end(),
        [](const FuncDelta& a, const FuncDelta& b) {
            if (a.req != b.req) return a.req > b.req;
            return a.resp > b.resp;
        });
    if (topn > 0 && funcs.size() > topn) funcs.resize(topn);

    std::time_t t = std::time(nullptr);
    std::tm tm{};
#if defined(_WIN32)
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    char ts[32] = { 0 };
    std::strftime(ts, sizeof(ts), "%F %T", &tm);

    std::ostringstream oss;
    oss << "\n===== BACK STATS (last " << interval_sec << "s) @ " << ts << " =====\n";
    oss << "req_total=" << s.req_total
        << " resp_total=" << s.resp_total
        << " ok=" << s.ok_total
        << " fail=" << s.fail_total
        << " db_err=" << s.db_err_total
        << " active_conns=" << s.active_conns
        << " login_ok=" << s.login_ok_total
        << "\n";
    oss << "---------------------------------------------------------------\n";
    oss << std::left
        << std::setw(8) << "func"
        << std::setw(10) << "req"
        << std::setw(10) << "resp"
        << std::setw(10) << "ok"
        << std::setw(10) << "fail"
        << std::setw(10) << "avg_ms"
        << "\n";

    for (const auto& fd : funcs) {
        uint64_t avg = 0;
        if (fd.resp > 0) avg = fd.total_cost_ms / fd.resp;

        oss << std::left
            << std::setw(8) << fd.func_id
            << std::setw(10) << fd.req
            << std::setw(10) << fd.resp
            << std::setw(10) << fd.ok
            << std::setw(10) << fd.fail
            << std::setw(10) << avg
            << "\n";
    }
    oss << "===============================================================\n";
    return oss.str();
}
