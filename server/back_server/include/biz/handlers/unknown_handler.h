#pragma once
#include "biz/handler.h"

class UnknownHandler : public IHandler {
public:
    BizResponse Handle(const BizRequest& req, MysqlClient& db) override;
};
