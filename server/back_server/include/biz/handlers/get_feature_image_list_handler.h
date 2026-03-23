#pragma once
#include "biz/handler.h"

/*
 * GetFeatureImageListHandler：func_id="2003"
 * - 输入 body: GetFeatureImageListReq
 * - 输出 body: GetFeatureImageListRespHeader + FeatureImageItem[count]
 */
class GetFeatureImageListHandler : public IHandler {
public:
    BizResponse Handle(const BizRequest& req, MysqlClient& db) override;
};