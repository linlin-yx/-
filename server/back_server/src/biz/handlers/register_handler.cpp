#include "biz/handlers/register_handler.h"

#include "biz/error_codes.h"
#include "dao/sms_code_dao.h"
#include "protocol/protocol_bodies.h"

#include <arpa/inet.h>

#include <cstring>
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

static bool IsAllZero32(const char* md5_32) {
    for (int i = 0; i < 32; ++i) {
        if (md5_32[i] != 0) return false;
    }
    return true;
}

static std::string GetPwdMd5OrDefault(const char md5_32[32]) {
    // 默认密码 123456 的 md5（小写）
    static const char* kMd5_123456 = "e10adc3949ba59abbe56e057f20f883e";

    if (!IsAllZero32(md5_32)) {
        // md5_32 可能无 '\0'，取满 32 字节
        return std::string(md5_32, md5_32 + 32);
    }
    return std::string(kMd5_123456, kMd5_123456 + 32);
}

static bool InsertUser(MysqlClient& db,
    const std::string& username,
    const std::string& mobile,
    const std::string& pwd_md5,
    bool& out_duplicate,
    uint64_t& out_user_id) {

    out_duplicate = false;
    out_user_id = 0;

    const std::string u = db.Escape(username);
    const std::string m = db.Escape(mobile);
    const std::string p = db.Escape(pwd_md5);

    // 注意：你 users 表字段可能不完全一致（以你项目的 users 表为准）
    // 这里假设存在字段：username, pwd_md5, status, mobile
    std::string sql =
        "INSERT INTO users (username, pwd_md5, status, mobile, created_at) VALUES ("
        "'" + u + "',"
        "'" + p + "',"
        "1,"
        "'" + m + "',"
        "NOW()"
        ");";

    if (!db.Exec(sql)) {
        // 1062 duplicate
        // MysqlClient 没暴露 errno，这里用保守策略：再查一次判断是否已存在
        uint64_t exists = 0;
        std::string chk =
            "SELECT id FROM users WHERE username='" + u + "' OR mobile='" + m + "' LIMIT 1;";
        if (db.QueryScalarUInt64(chk, exists) && exists > 0) {
            out_duplicate = true;
            out_user_id = exists;
            return true;
        }
        return false;
    }

    return db.QueryScalarUInt64("SELECT LAST_INSERT_ID();", out_user_id);
}

BizResponse RegisterHandler::Handle(const BizRequest& req, MysqlClient& db) {
    BizResponse resp;
    resp.conn_id = req.conn_id;
    resp.trans_id = req.trans_id;
    resp.func_id = req.func_id;

    RegisterResp out{};
    out.reg_ret = htonl(0);

    if (req.body_bytes.size() < sizeof(RegisterReq)) {
        resp.err_code = BizErrorCode::kBadBody;
        resp.err_msg = "bad body";
        resp.body_bytes.resize(sizeof(out));
        std::memcpy(resp.body_bytes.data(), &out, sizeof(out));
        return resp;
    }

    RegisterReq in{};
    std::memcpy(&in, req.body_bytes.data(), sizeof(in));

    const std::string username = FixedToString(in.mobile, sizeof(in.mobile));
    const std::string mobile = FixedToString(in.mobile, sizeof(in.mobile));
    const uint32_t code_int = ntohl((uint32_t)in.Verifycode);

    if (username.empty() || !IsDigits11(mobile) || code_int == 0) {
        resp.err_code = BizErrorCode::kBadBody;
        resp.err_msg = "bad args";
        resp.body_bytes.resize(sizeof(out));
        std::memcpy(resp.body_bytes.data(), &out, sizeof(out));
        return resp;
    }

    char codebuf[7]{ 0 };
    std::snprintf(codebuf, sizeof(codebuf), "%06u", (unsigned)code_int);
    const std::string code6(codebuf, codebuf + 6);

    // 校验并消费验证码（scene=1002 注册）
    bool ok = false;
    if (!SmsCodeDao::VerifyAndConsume(db, mobile, "1002", code6, ok)) {
        resp.err_code = BizErrorCode::kDbError;
        resp.err_msg = "db err";
        resp.body_bytes.resize(sizeof(out));
        std::memcpy(resp.body_bytes.data(), &out, sizeof(out));
        return resp;
    }
    if (!ok) {
        resp.err_code = BizErrorCode::kVerifyFail;
        resp.err_msg = "verify fail";
        resp.body_bytes.resize(sizeof(out));
        std::memcpy(resp.body_bytes.data(), &out, sizeof(out));
        return resp;
    }

    // 创建用户
    const std::string pwd_md5 = GetPwdMd5OrDefault(in.pwd_md5);
    bool duplicate = false;
    uint64_t user_id = 0;
    if (!InsertUser(db, username, mobile, pwd_md5, duplicate, user_id)) {
        resp.err_code = BizErrorCode::kDbError;
        resp.err_msg = "db err";
        resp.body_bytes.resize(sizeof(out));
        std::memcpy(resp.body_bytes.data(), &out, sizeof(out));
        return resp;
    }
    if (duplicate) {
        resp.err_code = BizErrorCode::kUserExists;
        resp.err_msg = "user exists";
        resp.body_bytes.resize(sizeof(out));
        std::memcpy(resp.body_bytes.data(), &out, sizeof(out));
        return resp;
    }

    resp.err_code = BizErrorCode::kOk;
    resp.err_msg = "OK";
    out.reg_ret = htonl(1);
    resp.body_bytes.resize(sizeof(out));
    std::memcpy(resp.body_bytes.data(), &out, sizeof(out));
    return resp;
}
