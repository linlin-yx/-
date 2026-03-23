#include "infra/frag_reassembler.h"
#include <chrono>

static uint64_t NowMs() {
    using namespace std::chrono;
    return (uint64_t)duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

FragReassembler::FragReassembler() {}

void FragReassembler::CleanupLocked(uint64_t now_ms) {
    for (auto it = bufs_.begin(); it != bufs_.end();) {
        if (now_ms - it->second.last_touch_ms > kExpireMs) it = bufs_.erase(it);
        else ++it;
    }
}

FragReassembler::Result FragReassembler::Push(const Key& key,
    uint8_t seq, uint8_t sum,
    const uint8_t* data, uint32_t len,
    std::vector<uint8_t>& out_full,
    const char*& out_err_msg) {

    out_full.clear();
    out_err_msg = "";

    if (sum <= 1) {
        out_full.assign(data, data + len);
        return Result::kReady;
    }
    if (sum > kMaxSum || seq == 0 || seq > sum) {
        out_err_msg = "bad seq/sum";
        return Result::kError;
    }

    const uint64_t now = NowMs();
    std::lock_guard<std::mutex> lk(mu_);
    CleanupLocked(now);

    Buf& buf = bufs_[key];
    if (buf.sum == 0) {
        buf.sum = sum;
        buf.parts.resize(sum);
        buf.got.assign(sum, 0);
        buf.got_cnt = 0;
        buf.total_bytes = 0;
    }
    if (buf.sum != sum) {
        bufs_.erase(key);
        out_err_msg = "sum mismatch";
        return Result::kError;
    }

    buf.last_touch_ms = now;
    const uint32_t idx = (uint32_t)(seq - 1);

    if (buf.got[idx]) {
        out_err_msg = "dup frag";
        return Result::kError;
    }
    if (buf.total_bytes + len > kMaxBytes) {
        bufs_.erase(key);
        out_err_msg = "too large";
        return Result::kError;
    }

    buf.parts[idx].assign(data, data + len);
    buf.got[idx] = 1;
    buf.got_cnt += 1;
    buf.total_bytes += len;

    if (buf.got_cnt < buf.sum) return Result::kNeedMore;

    out_full.reserve(buf.total_bytes);
    for (uint32_t i = 0; i < buf.sum; ++i) {
        const auto& part = buf.parts[i];
        out_full.insert(out_full.end(), part.begin(), part.end());
    }
    bufs_.erase(key);
    return Result::kReady;
}