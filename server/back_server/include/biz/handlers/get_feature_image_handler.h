#pragma once
#include "biz/handler.h"

// 2004：按 update_flowid 查询图片 meta（由前置读文件并分片下发）
class GetFeatureImageHandler : public IHandler {
public:
    BizResponse Handle(const BizRequest& req, MysqlClient& db) override;
};