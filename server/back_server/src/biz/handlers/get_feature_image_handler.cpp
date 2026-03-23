#include "biz/handlers/get_feature_image_handler.h"

#include "biz/error_codes.h"
#include "dao/feature_image_dao.h"
#include "protocol/protocol_bodies.h"

#include <arpa/inet.h>
#include <cstring>

static std::string FixedToString(const char* p, size_t n) {
    size_t end = 0;
    while (end < n && p[end] != '\0') ++end;
    return std::string(p, p + end);
}

BizResponse GetFeatureImageHandler::Handle(const BizRequest& req, MysqlClient& db) {
    BizResponse resp;
    resp.conn_id = req.conn_id;
    resp.trans_id = req.trans_id;
    resp.func_id = req.func_id;

    // 1) 校验包体
    if (req.body_bytes.size() < sizeof(GetFeatureImageReq)) {
        resp.err_code = BizErrorCode::kBadBody; // 0400
        resp.err_msg = "bad body";
        return resp;
    }

    // 2) 解析 flowid
    GetFeatureImageReq in{};
    std::memcpy(&in, req.body_bytes.data(), sizeof(in));
    const std::string flowid = FixedToString(in.update_flowid, sizeof(in.update_flowid));
    if (flowid.empty()) {
        resp.err_code = BizErrorCode::kBadBody;
        resp.err_msg = "empty flowid";
        return resp;
    }

    // 3) 查 DB 拿 meta
    FeatureImageMeta meta;
    bool found = false;
    if (!FeatureImageDao::GetMetaByFlowid(db, flowid, meta, found)) {
        resp.err_code = BizErrorCode::kDbError; // 0500
        resp.err_msg = "db error";
        return resp;
    }
    if (!found) {
        resp.err_code = BizErrorCode::kBadBody;
        resp.err_msg = "NO_SUCH_FLOWID";
        return resp;
    }
    if (meta.img_size == 0 || meta.img_path.empty()) {
        resp.err_code = BizErrorCode::kBadBody;
        resp.err_msg = "BAD_META";
        return resp;
    }

    // 4) 组 IPC-meta 回包（后置->前置）
    GetFeatureImageMetaResp out{};
    out.result = htonl(1);
    out.img_len = htonl((int32_t)meta.img_size);
    FillFixed(out.img_fmt, sizeof(out.img_fmt), meta.img_fmt.c_str());
    FillFixed(out.img_path, sizeof(out.img_path), meta.img_path.c_str());
    FillFixed(out.update_flowid, sizeof(out.update_flowid), flowid.c_str());

    resp.err_code = BizErrorCode::kOk; // 0000
    resp.err_msg = "OK";
    resp.body_bytes.resize(sizeof(out));
    std::memcpy(resp.body_bytes.data(), &out, sizeof(out));
    return resp;
}