#include "biz/handlers/upload_play_info_handler.h"

#include "biz/error_codes.h"
#include "dao/play_record_dao.h"
#include "protocol/protocol_bodies.h"

#include <arpa/inet.h>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <random>
#include <string>

static std::string FixedToString(const char* p, size_t n) {
    size_t len = 0;
    while (len < n && p[len] != '\0') ++len;
    return std::string(p, p + len);
}

static std::string NowFlowId23() {
    // 14(秒) + 3(ms) + 6(rand) = 23
    using namespace std::chrono;
    auto now = system_clock::now();
    auto ms = duration_cast<milliseconds>(now.time_since_epoch()) % 1000;

    std::time_t t = system_clock::to_time_t(now);
    std::tm tm{};
    localtime_r(&t, &tm);

    char t14[32]{ 0 };
    std::strftime(t14, sizeof(t14), "%Y%m%d%H%M%S", &tm);

    char ms3[4]{ 0 };
    std::snprintf(ms3, sizeof(ms3), "%03d", (int)ms.count());

    static thread_local std::mt19937 rng((unsigned)std::random_device{}());
    std::uniform_int_distribution<int> dist(0, 999999);
    char r6[7]{ 0 };
    std::snprintf(r6, sizeof(r6), "%06d", dist(rng));

    std::string out;
    out.reserve(23);
    out.append(t14, t14 + 14);
    out.append(ms3, ms3 + 3);
    out.append(r6, r6 + 6);
    if (out.size() != 23) out.resize(23, '0');
    return out;
}

// 可选：防止 user_id 写别人的 video_id（因为 FK 不保证 owner）
// true=该视频存在且属于该用户
static bool CheckVideoOwned(MysqlClient& db, uint64_t user_id, uint64_t video_id) {
    uint64_t found = 0;
    const std::string sql =
        "SELECT id FROM videos WHERE id=" + std::to_string(video_id) +
        " AND user_id=" + std::to_string(user_id) + " LIMIT 1;";
    if (!db.QueryScalarUInt64(sql, found)) return false; // DB错当作不通过
    return found != 0;
}

BizResponse UploadPlayInfoHandler::Handle(const BizRequest& req, MysqlClient& db) {
    BizResponse resp;
    resp.conn_id = req.conn_id;
    resp.trans_id = req.trans_id;
    resp.func_id = req.func_id;

    if (req.body_bytes.size() < sizeof(UploadPlayInfoReq)) {
        resp.err_code = BizErrorCode::kBadBody;
        resp.err_msg = "bad body";
        resp.body_bytes.resize(sizeof(UploadPlayInfoResp), 0);
        return resp;
    }

    UploadPlayInfoReq in{};
    std::memcpy(&in, req.body_bytes.data(), sizeof(in));

    const uint32_t user_id = ntohl((uint32_t)in.user_id);
    const uint32_t video_id = ntohl((uint32_t)in.video_id);
    const int seek_sec = (int)ntohl((uint32_t)in.seek_sec);
    const int duration_sec = (int)ntohl((uint32_t)in.duration_sec);

    if (user_id == 0 || video_id == 0) {
        resp.err_code = BizErrorCode::kBadBody;
        resp.err_msg = "bad id";
        resp.body_bytes.resize(sizeof(UploadPlayInfoResp), 0);
        return resp;
    }

    // owner 校验（强烈建议）
    if (!CheckVideoOwned(db, (uint64_t)user_id, (uint64_t)video_id)) {
        resp.err_code = BizErrorCode::kBadBody;
        resp.err_msg = "video not owned";
        resp.body_bytes.resize(sizeof(UploadPlayInfoResp), 0);
        return resp;
    }

    const std::string video_name = FixedToString(in.video_name, sizeof(in.video_name));
    const std::string play_time = FixedToString(in.play_time, sizeof(in.play_time)); // 19
    const std::string location = FixedToString(in.location, sizeof(in.location));

    const std::string flowid = NowFlowId23();

    if (!PlayRecordDao::Upsert(db,
        (uint64_t)user_id,
        (uint64_t)video_id,
        video_name,
        seek_sec < 0 ? 0 : seek_sec,
        duration_sec < 0 ? 0 : duration_sec,
        play_time,
        location,
        flowid,
        req.trans_id)) {
        resp.err_code = BizErrorCode::kDbError;
        resp.err_msg = "db err";
        resp.body_bytes.resize(sizeof(UploadPlayInfoResp), 0);
        return resp;
    }

    UploadPlayInfoResp out{};
    out.result = htonl(1);
    FillFixed(out.update_flowid, sizeof(out.update_flowid), flowid.c_str());

    resp.err_code = BizErrorCode::kOk;
    resp.err_msg = "OK";
    resp.body_bytes.resize(sizeof(out));
    std::memcpy(resp.body_bytes.data(), &out, sizeof(out));
    return resp;
}
