#pragma once
#include "biz/handler.h"

class SendSmsCodeHandler : public IHandler {
public:
    BizResponse Handle(const BizRequest& req, MysqlClient& db) override;
};
