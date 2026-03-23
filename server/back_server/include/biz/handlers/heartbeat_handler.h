#pragma once
#include "biz/handler.h"

/*
 * LoginHandler：func_id="1001"
 * - 输入 body: LoginReq（固定长度结构体）
 * - 输出 body: LoginResp（固定长度结构体）
 */
class HeartbeatHandler : public IHandler {
public:
    BizResponse Handle(const BizRequest& req, MysqlClient& db) override;
};
