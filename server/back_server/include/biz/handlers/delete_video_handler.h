#pragma once
#include "biz/handler.h"

class DeleteVideoHandler : public IHandler {
public:
    BizResponse Handle(const BizRequest& req, MysqlClient& db) override;
};
