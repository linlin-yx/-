#pragma once
#include <atomic>
#include <cstdint>
#include <string>

/*
 * BizLogPolicy：biz_logs 写入策略（方案A）
 *
 * 头文件规范：
 * - 只放类型/函数声明
 * - 不放复杂逻辑实现
 */
class BizLogPolicy {
public:
    enum class Mode {
        kNone = 0,     // 不写 biz_logs
        kRespOnly,     // 只写响应日志（默认推荐）
        kFull,         // 请求+响应都写（调试）
        kErrorOnly,    // 只写失败/异常响应
        kSample        // 采样写（错误永远写）
    };

    struct Config {
        Mode mode = Mode::kRespOnly;
        uint32_t sample_per_mille = 0; // 0~1000，仅 sample 模式用
        bool always_log_errors = true; // 强烈建议 true
    };

public:
    BizLogPolicy();
    explicit BizLogPolicy(const Config& cfg);

    void SetConfig(const Config& cfg);

    bool ShouldWriteReq() const;
    bool ShouldWriteResp(const std::string& err_code);

    static Mode ParseMode(const std::string& s);

private:
    static bool IsOk(const std::string& err_code);
    bool SampleHit();

private:
    Config cfg_;
    std::atomic<uint32_t> counter_;
};
