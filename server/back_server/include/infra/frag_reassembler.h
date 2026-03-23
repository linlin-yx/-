#pragma once
#include <cstdint>
#include <map>
#include <mutex>
#include <vector>

class FragReassembler {
public:
    enum class Result { kNeedMore = 0, kReady = 1, kError = 2 };

    struct Key {
        uint32_t conn_id = 0;
        uint64_t conn_uid = 0;
        uint32_t func_u32 = 0;
        uint32_t trans_id = 0;
        bool operator<(const Key& o) const {
            if (conn_id != o.conn_id) return conn_id < o.conn_id;
            if (conn_uid != o.conn_uid) return conn_uid < o.conn_uid;
            if (func_u32 != o.func_u32) return func_u32 < o.func_u32;
            return trans_id < o.trans_id;
        }
    };

    FragReassembler();

    Result Push(const Key& key,
        uint8_t seq,
        uint8_t sum,
        const uint8_t* data,
        uint32_t len,
        std::vector<uint8_t>& out_full,
        const char*& out_err_msg);

private:
    struct Buf {
        uint8_t sum = 0;
        uint32_t got_cnt = 0;
        uint32_t total_bytes = 0;
        uint64_t last_touch_ms = 0;
        std::vector<std::vector<uint8_t>> parts;
        std::vector<uint8_t> got;
    };

    void CleanupLocked(uint64_t now_ms);

private:
    static const uint32_t kMaxBytes = 8 * 1024 * 1024;
    static const uint8_t  kMaxSum = 255;
    static const uint64_t kExpireMs = 30000;

    std::mutex mu_;
    std::map<Key, Buf> bufs_;
};