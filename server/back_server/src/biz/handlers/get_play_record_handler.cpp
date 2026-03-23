#include "biz/handlers/get_play_record_handler.h"

#include "biz/error_codes.h"
#include "dao/play_record_dao.h"
#include "protocol/protocol_bodies.h"

#include <arpa/inet.h>
#include <cstring>

BizResponse GetPlayRecordHandler::Handle(const BizRequest& req, MysqlClient& db) {
    BizResponse resp;
    resp.conn_id = req.conn_id;
    resp.trans_id = req.trans_id;
    resp.func_id = req.func_id;

    if (req.body_bytes.size() < sizeof(GetPlayRecordReq)) {
        resp.err_code = BizErrorCode::kBadBody;
        resp.err_msg = "bad body";
        resp.body_bytes.resize(sizeof(GetPlayRecordResp), 0);
        return resp;
    }

    GetPlayRecordReq in{};
    std::memcpy(&in, req.body_bytes.data(), sizeof(in));

    const uint32_t user_id = ntohl((uint32_t)in.user_id);
    const uint32_t video_id = ntohl((uint32_t)in.video_id);

    if (user_id == 0 || video_id == 0) {
        resp.err_code = BizErrorCode::kBadBody;
        resp.err_msg = "bad id";
        resp.body_bytes.resize(sizeof(GetPlayRecordResp), 0);
        return resp;
    }

    bool found = false;
    PlayRecordRow row;
    if (!PlayRecordDao::Get(db, (uint64_t)user_id, (uint64_t)video_id, found, row)) {
        resp.err_code = BizErrorCode::kDbError;
        resp.err_msg = "db err";
        resp.body_bytes.resize(sizeof(GetPlayRecordResp), 0);
        return resp;
    }

    GetPlayRecordResp out{};
    out.user_id = htonl(user_id);
    out.video_id = htonl(video_id);

    if (found) {
        out.video_seek = htonl((uint32_t)std::max(0, row.seek_sec));
        out.video_duration = htonl((uint32_t)std::max(0, row.duration_sec));
        FillFixed(out.update_flowid, sizeof(out.update_flowid), row.update_flowid.c_str());
    }
    else {
        out.video_seek = htonl(0);
        out.video_duration = htonl(0);
        // 不存在也算成功：flowid 填 23 个 '0'
        FillFixed(out.update_flowid, sizeof(out.update_flowid), "00000000000000000000000");
    }

    resp.err_code = BizErrorCode::kOk;
    resp.err_msg = found ? "OK" : "no record";
    resp.body_bytes.resize(sizeof(out));
    std::memcpy(resp.body_bytes.data(), &out, sizeof(out));
    return resp;
}
