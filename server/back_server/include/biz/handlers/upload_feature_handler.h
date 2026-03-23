#pragma once
#include "biz/handler.h"

/*
 * UploadFeatureHandler：func_id="2001"
 * - 输入 body: UploadFeatureReqFixed + img_bytes[img_len]（重组后完整体）
 * - 输出 body: UploadFeatureResp
 */
class UploadFeatureHandler : public IHandler {
public:
    BizResponse Handle(const BizRequest& req, MysqlClient& db) override;
};