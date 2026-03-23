#include "biz/handlers/login_handler.h"

#include "biz/error_codes.h"
#include "dao/user_dao.h"
#include "protocol/protocol_bodies.h"

#include <arpa/inet.h>
#include <cstring>
#include <string>

static std::string FixedToString(const char* p, size_t n) {
    size_t len = 0;
    while (len < n && p[len] != '\0') ++len;
    return std::string(p, p + len);
}

static std::string FixedToStringRaw(const char* p, size_t n) {
    // pwd_md5 固定 32 字节，通常不带 '\0'
    return std::string(p, p + n);
}

BizResponse LoginHandler::Handle(const BizRequest& req, MysqlClient& db) {
    BizResponse resp;
    resp.conn_id = req.conn_id;
    resp.trans_id = req.trans_id;
    resp.func_id = req.func_id;

    if (req.body_bytes.size() < sizeof(LoginReq)) {
        resp.err_code = BizErrorCode::kBadBody;
        resp.err_msg = "bad body";
        resp.body_bytes.resize(sizeof(LoginResp), 0);
        return resp;
    }

    LoginReq lr{};
    std::memcpy(&lr, req.body_bytes.data(), sizeof(LoginReq));

    const std::string username = FixedToString(lr.username, sizeof(lr.username));
    const std::string pwd_md5 = FixedToStringRaw(lr.pwd_md5, sizeof(lr.pwd_md5));

    uint64_t user_id = 0;
    if (!UserDao::VerifyLogin(db, username, pwd_md5, user_id)) {
        resp.err_code = BizErrorCode::kDbError;
        resp.err_msg = "db err";
        resp.body_bytes.resize(sizeof(LoginResp), 0);
        return resp;
    }

    if (user_id != 0) {
        if (!UserDao::UpdateLastLogin(db, user_id, req.client_ip)) {
            resp.err_code = BizErrorCode::kDbError;
            resp.err_msg = "db err";
            resp.body_bytes.resize(sizeof(LoginResp), 0);
            return resp;
        }
    }

    LoginResp out{};
    out.user_id = htonl(static_cast<uint32_t>(user_id));
    out.login_ret = htonl(user_id ? 1 : 0);

    resp.body_bytes.resize(sizeof(LoginResp));
    std::memcpy(resp.body_bytes.data(), &out, sizeof(out));

    if (user_id != 0) {
        resp.err_code = BizErrorCode::kOk;
        resp.err_msg = "OK";
    }
    else {
        resp.err_code = BizErrorCode::kLoginFail;
        resp.err_msg = "login fail";
    }
    return resp;
}
