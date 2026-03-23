#pragma once
#include "biz/handler.h"

class GetPlayRecordHandler : public IHandler {
public:
    BizResponse Handle(const BizRequest& req, MysqlClient& db) override;
};
