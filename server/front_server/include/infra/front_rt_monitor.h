#pragma once
#include <cstdint>
#include <mutex>
#include <string>
#include <unordered_map>
#include <atomic>
#include "infra/stats.h"

/*
 * FrontRtMonitor：前置实时监控数据（内存态）
 * - OnAccept/OnClose：维护连接表
 * - OnRecvPacket：按“拆包成功”统计真实请求
 * - OnSendBytes：统计真实发送字节
 * - DumpTopN：输出当前快照（给 rt_thread 写日志用）
 */
class FrontRtMonitor {
public:
    struct Session {
        std::string peer_ip;
        std::string last_func;     // 最近一次业务 func_id（4字节字符串）
        uint32_t last_body_len = 0;
        uint32_t last_send_bytes = 0;

        uint64_t req_cnt = 0;      // 该连接已处理的业务包数
    };

    explicit FrontRtMonitor(Stats* stats) : stats_(stats) {}

    void OnAccept(int conn_id, const std::string& peer_ip);
    void OnClose(int conn_id);

    // 解出一个完整业务包后调用（TryPopDecoded 成功时）
    void OnRecvPacket(int conn_id, const std::string& func_id, uint32_t body_len, const std::string& peer_ip);

    // FlushOut 实际写出 n 字节后调用
    void OnSendBytes(int conn_id, uint32_t nbytes);

    std::string DumpTopN(size_t n) const;

    bool ConsumeDirty() const { return dirty_.exchange(false); }

private:
    Stats* stats_ = nullptr;
    mutable std::mutex mu_;
    std::unordered_map<int, Session> sessions_;

    mutable std::atomic<bool> dirty_{ false };
};
