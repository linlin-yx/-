#pragma once
#include "biz/handler.h"

class UploadPlayInfoHandler : public IHandler {
public:
    BizResponse Handle(const BizRequest& req, MysqlClient& db) override;
};

