#include "infra/biz_log_policy.h"

#include <cstdlib>

BizLogPolicy::BizLogPolicy() : cfg_(), counter_(0) {}

BizLogPolicy::BizLogPolicy(const Config& cfg) : cfg_(cfg), counter_(0) {}

void BizLogPolicy::SetConfig(const Config& cfg) {
    cfg_ = cfg;
}

BizLogPolicy::Mode BizLogPolicy::ParseMode(const std::string& s) {
    if (s == "none") return Mode::kNone;
    if (s == "resp_only") return Mode::kRespOnly;
    if (s == "full") return Mode::kFull;
    if (s == "error_only") return Mode::kErrorOnly;
    if (s == "sample") return Mode::kSample;
    return Mode::kRespOnly;
}

bool BizLogPolicy::IsOk(const std::string& s) {
    if (s.size() < 4) return false;
    return (s[0] == '0' && s[1] == '0' && s[2] == '0' && s[3] == '0');
}

bool BizLogPolicy::ShouldWriteReq() const {
    return cfg_.mode == Mode::kFull;
}

bool BizLogPolicy::SampleHit() {
    const uint32_t per_mille = cfg_.sample_per_mille;
    if (per_mille == 0) return false;
    if (per_mille >= 1000) return true;

    uint32_t x = counter_.fetch_add(1, std::memory_order_relaxed);
    return (x % 1000u) < per_mille;
}

bool BizLogPolicy::ShouldWriteResp(const std::string& err_code) {
    if (cfg_.mode == Mode::kNone) return false;

    const bool ok = IsOk(err_code);
    if (!ok && cfg_.always_log_errors) return true;

    switch (cfg_.mode) {
    case Mode::kRespOnly:
        return true;
    case Mode::kFull:
        return true;
    case Mode::kErrorOnly:
        return !ok;
    case Mode::kSample:
        return SampleHit();
    default:
        return false;
    }
}
