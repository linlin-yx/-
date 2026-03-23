#include "biz/handlers/get_feature_image_list_handler.h"

#include "biz/error_codes.h"
#include "dao/feature_image_dao.h"
#include "protocol/protocol_bodies.h"

#include <arpa/inet.h>
#include <cstring>

static std::string TrimTo19(const std::string& s) {
    if (s.size() >= 19) return s.substr(0, 19);
    std::string t = s;
    t.resize(19, '\0');
    return t;
}

BizResponse GetFeatureImageListHandler::Handle(const BizRequest& req, MysqlClient& db) {
    BizResponse resp;
    resp.conn_id = req.conn_id;
    resp.trans_id = req.trans_id;
    resp.func_id = req.func_id;

    if (req.body_bytes.size() < sizeof(GetFeatureImageListReq)) {
        resp.err_code = BizErrorCode::kBadBody;
        resp.err_msg = "bad body";
        resp.body_bytes.clear();
        return resp;
    }

    GetFeatureImageListReq in{};
    std::memcpy(&in, req.body_bytes.data(), sizeof(in));

    int32_t user_id = (int32_t)ntohl((uint32_t)in.user_id);
    int32_t offset = (int32_t)ntohl((uint32_t)in.offset);
    int32_t limit = (int32_t)ntohl((uint32_t)in.limit);

    if (user_id <= 0) {
        resp.err_code = BizErrorCode::kBadBody;
        resp.err_msg = "bad user_id";
        return resp;
    }
    if (offset < 0) offset = 0;
    if (limit <= 0) limit = 10;

    // IPC=4096：body<=4021；item=42，header=12 => count<=95
    if (limit > 95) limit = 95;

    uint32_t total = 0;
    if (!FeatureImageDao::CountByUser(db, (uint64_t)user_id, total)) {
        resp.err_code = BizErrorCode::kDbError;
        resp.err_msg = "db err";
        return resp;
    }

    std::vector<FeatureImageMiniRow> rows;
    if (!FeatureImageDao::ListMiniByUser(db, (uint64_t)user_id, offset, limit, rows)) {
        resp.err_code = BizErrorCode::kDbError;
        resp.err_msg = "db err";
        return resp;
    }

    GetFeatureImageListRespHeader hdr{};
    hdr.result = htonl(1);
    hdr.total = htonl((int32_t)total);
    hdr.count = htonl((int32_t)rows.size());

    resp.body_bytes.resize(sizeof(hdr) + rows.size() * sizeof(FeatureImageItem));
    std::memcpy(resp.body_bytes.data(), &hdr, sizeof(hdr));

    uint8_t* p = resp.body_bytes.data() + sizeof(hdr);
    for (size_t i = 0; i < rows.size(); ++i) {
        FeatureImageItem it{};
        const std::string t19 = TrimTo19(rows[i].created_at);
        FillFixed(it.created_at, sizeof(it.created_at), t19.c_str());
        FillFixed(it.update_flowid, sizeof(it.update_flowid), rows[i].update_flowid.c_str());
        std::memcpy(p + i * sizeof(FeatureImageItem), &it, sizeof(it));
    }

    resp.err_code = BizErrorCode::kOk;
    resp.err_msg = "OK";
    return resp;
}