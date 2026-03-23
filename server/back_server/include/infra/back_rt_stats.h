#pragma once
#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

/*
 * BackRtStats：后置运行时统计
 *
 * 目标：
 * - 低侵入：BackApp 在“收到请求/完成响应”两个点调用即可
 * - 可读输出：每 5 秒打印一次区间统计（delta），并包含 avg_ms
 *
 * 统计维度：
 * - 全局：req/resp/ok/fail/db_err
 * - 按 func_id：req/resp/ok/fail/avg_ms
 * - 区间活跃连接数：distinct conn_id 数（来自 IPC envelope 的 conn_id）
 * - 登录成功次数：func_id==1001 && ok
 *
 * 注意：
 * - 本模块不依赖 DB，不影响业务主链路
 * - 用 mutex 保护 map/set（业务函数数量有限，这种方案清晰可靠）
 */
class BackRtStats {
public:
    struct FuncDelta {
        std::string func_id;
        uint64_t req = 0;
        uint64_t resp = 0;
        uint64_t ok = 0;
        uint64_t fail = 0;
        uint64_t total_cost_ms = 0; // 用于 avg_ms=total_cost_ms/resp
    };

    struct DeltaSnapshot {
        uint64_t req_total = 0;
        uint64_t resp_total = 0;
        uint64_t ok_total = 0;
        uint64_t fail_total = 0;
        uint64_t db_err_total = 0;

        uint64_t login_ok_total = 0; // 区间内登录成功次数
        uint64_t active_conns = 0;   // 区间内出现过请求的 conn_id 去重数量

        std::vector<FuncDelta> funcs; // 区间内 func 明细
    };

public:
    BackRtStats();

    // 收到一个请求（解包成功后调用）
    void OnRequest(const std::string& func_id, int conn_id);

    // 完成一个响应（业务处理结束后调用）
    // err_code：协议 4 字节错误码，"0000" 认为 ok
    void OnResponse(const std::string& func_id, const std::string& err_code, int cost_ms);

    // DB 相关错误计数（可选：比如写 biz_logs 失败、Acquire 失败）
    void OnDbError();

    // 生成一次区间报表并清空区间计数（打印线程调用）
    DeltaSnapshot SnapshotAndReset();

    // 直接返回适合打印到控制台的字符串；若区间无数据返回空串
    std::string DumpAndResetText(int interval_sec, size_t topn);

    static std::string FormatText(const DeltaSnapshot& s, int interval_sec, size_t topn);

private:
    static std::string FixFuncId4(const std::string& s);
    static bool IsOkErrCode(const std::string& s);

private:
    // 区间全局计数
    std::atomic<uint64_t> d_req_{ 0 };
    std::atomic<uint64_t> d_resp_{ 0 };
    std::atomic<uint64_t> d_ok_{ 0 };
    std::atomic<uint64_t> d_fail_{ 0 };
    std::atomic<uint64_t> d_db_err_{ 0 };
    std::atomic<uint64_t> d_login_ok_{ 0 };

    // 区间 func 明细 + conn_id 去重
    std::mutex mu_;
    std::unordered_map<std::string, FuncDelta> d_funcs_;
    std::unordered_set<int> d_active_conns_;
};
