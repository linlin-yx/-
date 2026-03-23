#include "biz/handlers/send_sms_code_handler.h"

#include "biz/error_codes.h"              // BizErrorCode
#include "biz/sms/ihuyi_sms_sender.h"
#include "dao/sms_code_dao.h"
#include "protocol/protocol_bodies.h"

#include <arpa/inet.h>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <random>
#include <string>

static std::string FixedToString(const char* p, size_t n) {
    size_t len = 0;
    while (len < n && p[len] != '\0') ++len;
    return std::string(p, p + len);
}

static bool IsDigits11(const std::string& s) {
    if (s.size() != 11) return false;
    for (char c : s) if (c < '0' || c > '9') return false;
    return true;
}

static std::string NowFlowId23() {
    // 14(YYYYMMDDHHMMSS)+3(ms)+6(rand)=23
    using namespace std::chrono;
    auto now = system_clock::now();
    auto ms = duration_cast<milliseconds>(now.time_since_epoch()) % 1000;

    std::time_t t = system_clock::to_time_t(now);
    std::tm tm{};
    localtime_r(&t, &tm);

    char t14[32]{ 0 };
    std::strftime(t14, sizeof(t14), "%Y%m%d%H%M%S", &tm);

    char ms3[4]{ 0 };
    std::snprintf(ms3, sizeof(ms3), "%03d", (int)ms.count());

    static thread_local std::mt19937 rng((unsigned)std::random_device{}());
    std::uniform_int_distribution<int> dist(0, 999999);
    char r6[7]{ 0 };
    std::snprintf(r6, sizeof(r6), "%06d", dist(rng));

    std::string out;
    out.reserve(23);
    out.append(t14, t14 + 14);
    out.append(ms3, ms3 + 3);
    out.append(r6, r6 + 6);
    if (out.size() != 23) out.resize(23, '0');
    return out;
}

static std::string GenCode6() {
    static thread_local std::mt19937 rng((unsigned)std::random_device{}());
    std::uniform_int_distribution<int> dist(0, 999999);
    int v = dist(rng);
    char buf[7]{ 0 };
    std::snprintf(buf, sizeof(buf), "%06d", v);
    return std::string(buf, buf + 6);
}

static bool EnvIs1(const char* k) {
    const char* v = std::getenv(k);
    return (v && std::string(v) == "1");
}

BizResponse SendSmsCodeHandler::Handle(const BizRequest& req, MysqlClient& db) {
    BizResponse resp;
    resp.conn_id = req.conn_id;
    resp.trans_id = req.trans_id;
    resp.func_id = req.func_id;

    SendSmsCodeResp out{};
    out.result = htonl(0);
    out.expire_sec = htonl(300);
    out.retry_after_sec = htonl(0);
    std::memset(out.debug_code, 0, sizeof(out.debug_code));
    FillFixed(out.update_flowid, sizeof(out.update_flowid), "00000000000000000000000");

    if (req.body_bytes.size() < sizeof(SendSmsCodeReq)) {
        resp.err_code = BizErrorCode::kBadBody;
        resp.err_msg = "bad body";
        resp.body_bytes.resize(sizeof(out));
        std::memcpy(resp.body_bytes.data(), &out, sizeof(out));
        return resp;
    }

    SendSmsCodeReq in{};
    std::memcpy(&in, req.body_bytes.data(), sizeof(in));

    const std::string mobile = FixedToString(in.mobile, sizeof(in.mobile));
    const std::string scene = "1002";

    if (!IsDigits11(mobile)) {
        resp.err_code = BizErrorCode::kBadMobile;
        resp.err_msg = "bad mobile";
        resp.body_bytes.resize(sizeof(out));
        std::memcpy(resp.body_bytes.data(), &out, sizeof(out));
        return resp;
    }

    // 频控（默认 60 秒）
    const int min_interval = 60;
    int retry_after = 0;
    if (!SmsCodeDao::CanSendNow(db, mobile, scene, min_interval, retry_after)) {
        resp.err_code = BizErrorCode::kDbError;
        resp.err_msg = "db err";
        resp.body_bytes.resize(sizeof(out));
        std::memcpy(resp.body_bytes.data(), &out, sizeof(out));
        return resp;
    }

    if (retry_after > 0) {
        resp.err_code = BizErrorCode::kSmsTooFast;
        resp.err_msg = "too fast";
        out.retry_after_sec = htonl((uint32_t)retry_after);
        FillFixed(out.update_flowid, sizeof(out.update_flowid), NowFlowId23().c_str());
        resp.body_bytes.resize(sizeof(out));
        std::memcpy(resp.body_bytes.data(), &out, sizeof(out));
        return resp;
    }

    const int expire_sec = 300; // 5分钟
    const std::string code6 = GenCode6();

    // 先落库（便于 MOCK / 失败也能追踪）
    if (!SmsCodeDao::UpsertNewCode(db, mobile, scene, code6, expire_sec)) {
        resp.err_code = BizErrorCode::kDbError;
        resp.err_msg = "db err";
        resp.body_bytes.resize(sizeof(out));
        std::memcpy(resp.body_bytes.data(), &out, sizeof(out));
        return resp;
    }

    // 再调用短信平台（MOCK 或真实）
    IhuyiSmsSender::Result sr = IhuyiSmsSender::SendVerifyCode(mobile, code6);
    if (!sr.ok) {
        resp.err_code = BizErrorCode::kSmsProviderFail;
        resp.err_msg = sr.provider_msg.empty() ? "sms provider fail" : sr.provider_msg;
        // 这里不回滚 DB：验证码已生成，但发送失败；可由客户端重试（频控会挡住，实际可放宽：失败不计频控）
        // 若你希望失败不计频控，可在 DB 里额外记录 send_state，本项目先不扩表。
        FillFixed(out.update_flowid, sizeof(out.update_flowid), NowFlowId23().c_str());
        resp.body_bytes.resize(sizeof(out));
        std::memcpy(resp.body_bytes.data(), &out, sizeof(out));
        return resp;
    }

    // 成功
    resp.err_code = BizErrorCode::kOk;
    resp.err_msg = "OK";

    out.result = htonl(1);
    out.expire_sec = htonl((uint32_t)expire_sec);
    out.retry_after_sec = htonl(0);
    FillFixed(out.update_flowid, sizeof(out.update_flowid), NowFlowId23().c_str());

    // 开发自动化：回填 debug_code（生产建议关闭）
    if (EnvIs1("MOCK_SMS")) {
        std::memcpy(out.debug_code, code6.data(), 6);
    }
    else {
        std::memset(out.debug_code, 0, sizeof(out.debug_code));
    }

    resp.body_bytes.resize(sizeof(out));
    std::memcpy(resp.body_bytes.data(), &out, sizeof(out));
    return resp;
}
