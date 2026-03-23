#include "biz/handlers/heartbeat_handler.h"

#include "biz/error_codes.h"
#include "protocol/protocol_bodies.h"

#include <arpa/inet.h>
#include <cstring>

BizResponse HeartbeatHandler::Handle(const BizRequest& req, MysqlClient& db) {
    (void)db; // 心跳无需 DB

    BizResponse resp;
    resp.conn_id = req.conn_id;
    resp.trans_id = req.trans_id;
    resp.func_id = req.func_id;

    // 1) body 校验（严格模式：不符合就返回 0400）
    if (req.body_bytes.size() < sizeof(HeartbeatReq)) {
        HeartbeatResp out{};
        out.ok = htonl(0);

        resp.err_code = BizErrorCode::kBadBody;
        resp.err_msg = "bad body";
        resp.body_bytes.resize(sizeof(out));
        std::memcpy(resp.body_bytes.data(), &out, sizeof(out));
        return resp;
    }

    // 2) 解析请求（目前只做格式校验，不做 user_id 绑定）
    HeartbeatReq in{};
    std::memcpy(&in, req.body_bytes.data(), sizeof(in));
    // uint32_t user_id = ntohl((uint32_t)in.user_id); // 如需校验可启用
    // ts[14] 不要求 '\0'，不做字符串处理

    // 3) 回应 ok=1
    HeartbeatResp out{};
    out.ok = htonl(1);

    resp.err_code = BizErrorCode::kOk;
    resp.err_msg = "OK";
    resp.body_bytes.resize(sizeof(out));
    std::memcpy(resp.body_bytes.data(), &out, sizeof(out));
    return resp;
}