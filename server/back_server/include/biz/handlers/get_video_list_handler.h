#pragma once
#include "biz/handler.h"

/*
 * GetVideoListHandler：func_id="2020"
 * - 输入 body: GetVideoListReq
 * - 输出 body: GetVideoListRespHeader + VideoItem[count]
 */
class GetVideoListHandler : public IHandler {
public:
    BizResponse Handle(const BizRequest& req, MysqlClient& db) override;
};
