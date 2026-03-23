#include "biz/handlers/upload_video_meta_handler.h"

#include "biz/error_codes.h"
#include "dao/video_dao.h"
#include "protocol/protocol_bodies.h"

#include <arpa/inet.h>

#include <chrono>
#include <cstdio>
#include <ctime>
#include <cstring>
#include <random>

static std::string FixedToString(const char* p, size_t n) {
    size_t len = 0;
    while (len < n && p[len] != '\0') ++len;
    return std::string(p, p + len);
}

static std::string NowFlowId23() {
    // 17(YYYYMMDDHHMMSSmmm) + 6(rand) = 23
    using namespace std::chrono;
    auto now = system_clock::now();
    auto ms = duration_cast<milliseconds>(now.time_since_epoch()) % 1000;

    std::time_t t = system_clock::to_time_t(now);
    std::tm tm{};
#if defined(_WIN32)
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif

    char buf[32]{ 0 };
    std::strftime(buf, sizeof(buf), "%Y%m%d%H%M%S", &tm);

    char ms3[4]{ 0 };
    std::snprintf(ms3, sizeof(ms3), "%03d", (int)ms.count());

    static thread_local std::mt19937 rng((unsigned)std::random_device{}());
    std::uniform_int_distribution<int> dist(0, 999999);
    char r6[7]{ 0 };
    std::snprintf(r6, sizeof(r6), "%06d", dist(rng));

    std::string out;
    out.reserve(23);
    out.append(buf, buf + 14);
    out.append(ms3, ms3 + 3);
    out.append(r6, r6 + 6);
    if (out.size() != 23) out.resize(23, '0');
    return out;
}

BizResponse UploadVideoMetaHandler::Handle(const BizRequest& req, MysqlClient& db) {
    BizResponse resp;
    resp.conn_id = req.conn_id;
    resp.trans_id = req.trans_id;
    resp.func_id = req.func_id;

    if (req.body_bytes.size() < sizeof(UploadVideoMetaReq)) {
        resp.err_code = BizErrorCode::kBadBody;
        resp.err_msg = "bad body";
        resp.body_bytes.resize(sizeof(UploadVideoMetaResp), 0);
        return resp;
    }

    UploadVideoMetaReq in{};
    std::memcpy(&in, req.body_bytes.data(), sizeof(in));

    const uint32_t user_id = ntohl((uint32_t)in.user_id);
    if (user_id == 0) {
        resp.err_code = BizErrorCode::kBadBody;
        resp.err_msg = "bad user_id";
        resp.body_bytes.resize(sizeof(UploadVideoMetaResp), 0);
        return resp;
    }

    const std::string video_name = FixedToString(in.video_name, sizeof(in.video_name));
    const std::string video_path = FixedToString(in.video_path, sizeof(in.video_path));
    const std::string cover_path = FixedToString(in.cover_path, sizeof(in.cover_path));
    const std::string cover_fmt = FixedToString(in.cover_fmt, sizeof(in.cover_fmt));

    if (video_path.empty() || cover_path.empty()) {
        resp.err_code = BizErrorCode::kBadBody;
        resp.err_msg = "empty path";
        resp.body_bytes.resize(sizeof(UploadVideoMetaResp), 0);
        return resp;
    }

    uint64_t video_id = 0;
    if (!VideoDao::UpsertMeta(db,
        (uint64_t)user_id,
        video_name.empty() ? "(noname)" : video_name,
        video_path,
        cover_path,
        cover_fmt.empty() ? "JPG" : cover_fmt,
        req.client_ip,
        video_id)) {
        resp.err_code = BizErrorCode::kDbError;
        resp.err_msg = "db err";
        resp.body_bytes.resize(sizeof(UploadVideoMetaResp), 0);
        return resp;
    }

    UploadVideoMetaResp out{};
    out.result = htonl(1);
    out.video_id = htonl((uint32_t)video_id);
    FillFixed(out.update_flowid, sizeof(out.update_flowid), NowFlowId23().c_str());

    resp.err_code = BizErrorCode::kOk;
    resp.err_msg = "OK";
    resp.body_bytes.resize(sizeof(out));
    std::memcpy(resp.body_bytes.data(), &out, sizeof(out));
    return resp;
}
