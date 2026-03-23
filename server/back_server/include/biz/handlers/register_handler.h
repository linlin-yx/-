#pragma once
#include "biz/handler.h"

class RegisterHandler : public IHandler {
public:
    BizResponse Handle(const BizRequest& req, MysqlClient& db) override;
};
