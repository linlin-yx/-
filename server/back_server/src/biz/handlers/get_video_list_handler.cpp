#include "biz/handlers/get_video_list_handler.h"

#include "biz/error_codes.h"
#include "dao/video_dao.h"
#include "protocol/protocol_bodies.h"

#include <arpa/inet.h>

#include <cstring>
#include <vector>

BizResponse GetVideoListHandler::Handle(const BizRequest& req, MysqlClient& db) {
    BizResponse resp;
    resp.conn_id = req.conn_id;
    resp.trans_id = req.trans_id;
    resp.func_id = req.func_id;

    if (req.body_bytes.size() < sizeof(GetVideoListReq)) {
        resp.err_code = BizErrorCode::kBadBody;
        resp.err_msg = "bad body";
        GetVideoListRespHeader h{};
        h.result = htonl(0);
        h.count = htonl(0);
        resp.body_bytes.resize(sizeof(h));
        std::memcpy(resp.body_bytes.data(), &h, sizeof(h));
        return resp;
    }

    GetVideoListReq in{};
    std::memcpy(&in, req.body_bytes.data(), sizeof(in));

    const uint32_t user_id = ntohl((uint32_t)in.user_id);
    int offset = (int)ntohl((uint32_t)in.offset);
    int limit = (int)ntohl((uint32_t)in.limit);

    if (user_id == 0) {
        resp.err_code = BizErrorCode::kBadBody;
        resp.err_msg = "bad user_id";
        GetVideoListRespHeader h{};
        h.result = htonl(0);
        h.count = htonl(0);
        resp.body_bytes.resize(sizeof(h));
        std::memcpy(resp.body_bytes.data(), &h, sizeof(h));
        return resp;
    }

    if (offset < 0) offset = 0;
    if (limit <= 0) limit = 10;
    if (limit > 50) limit = 50; // 防止响应过大（单包 max 65535）

    std::vector<VideoRow> rows;
    if (!VideoDao::ListByUser(db, (uint64_t)user_id, offset, limit, rows)) {
        resp.err_code = BizErrorCode::kDbError;
        resp.err_msg = "db err";
        GetVideoListRespHeader h{};
        h.result = htonl(0);
        h.count = htonl(0);
        resp.body_bytes.resize(sizeof(h));
        std::memcpy(resp.body_bytes.data(), &h, sizeof(h));
        return resp;
    }

    GetVideoListRespHeader h{};
    h.result = htonl(1);
    h.count = htonl((uint32_t)rows.size());

    const size_t body_len = sizeof(GetVideoListRespHeader) + rows.size() * sizeof(VideoItem);
    resp.body_bytes.resize(body_len);

    std::memcpy(resp.body_bytes.data(), &h, sizeof(h));

    uint8_t* p = resp.body_bytes.data() + sizeof(GetVideoListRespHeader);
    for (size_t i = 0; i < rows.size(); ++i) {
        const VideoRow& r = rows[i];
        VideoItem it{};
        it.video_id = htonl((uint32_t)r.id);
        FillFixed(it.video_name, sizeof(it.video_name), r.video_name.c_str());
        FillFixed(it.video_path, sizeof(it.video_path), r.video_path.c_str());
        FillFixed(it.cover_path, sizeof(it.cover_path), r.cover_path.c_str());
        FillFixed(it.cover_fmt, sizeof(it.cover_fmt), r.cover_fmt.c_str());
        std::memcpy(p, &it, sizeof(it));
        p += sizeof(it);
    }

    resp.err_code = BizErrorCode::kOk;
    resp.err_msg = "OK";
    return resp;
}
