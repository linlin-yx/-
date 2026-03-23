#pragma once
#include <cstdint>
#include <string>

#include "db/mysql_client.h"

// trans_dedup：强幂等去重
// 唯一键： (user_id, trans_id)
// 流程：TryAcquire() 插入占位(PEND)；Leader UpdateResult() 写入最终 pkt；Follower Wait/GetResult() 读出 pkt。
class TransDedupDao {
public:
    // 尝试成为 leader：插入占位行(resp_code='PEND', resp_body='')
    // - out_acquired=true  => 本请求成为 leader，应执行 handler，然后 UpdateResult
    // - out_acquired=false => 已存在该 trans，当前为 follower，应等待 GetResult
    // 返回 false 表示 DB 错
    static bool TryAcquire(MysqlClient& cli,
        uint64_t user_id,
        uint64_t trans_id,
        const std::string& func_id4,
        bool& out_acquired);

    // 读取结果：
    // - out_done=true  => resp_code != 'PEND'，resp_pkt 已就绪
    // - out_done=false => 仍在处理中
    static bool GetResult(MysqlClient& cli,
        uint64_t user_id,
        uint64_t trans_id,
        std::string& out_resp_code4,
        std::string& out_resp_pkt_bytes,
        bool& out_done);

    // Leader 写入最终结果（缓存完整 pkt）
    static bool UpdateResult(MysqlClient& cli,
        uint64_t user_id,
        uint64_t trans_id,
        const std::string& resp_code4,
        const std::string& resp_pkt_bytes);

private:
    static std::string ToHex(const void* data, size_t len);
    static bool FromHex(const std::string& hex, std::string& out_bytes);
};
