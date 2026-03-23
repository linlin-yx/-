#pragma once
#include "biz/handler.h"

/*
 * UploadVideoMetaHandler：func_id="2021"
 * - 输入 body: UploadVideoMetaReq
 * - 输出 body: UploadVideoMetaResp
 */
class UploadVideoMetaHandler : public IHandler {
public:
    BizResponse Handle(const BizRequest& req, MysqlClient& db) override;
};
