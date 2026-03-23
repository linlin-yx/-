#include "biz/handlers/delete_video_handler.h"

#include "dao/video_dao.h"
#include "protocol/protocol_bodies.h"

#include <arpa/inet.h>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <random>
#include <string>

// 生成 23 字节 flowid：14(秒) + 3(ms) + 6(rand)
static std::string NowFlowId23() {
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

BizResponse DeleteVideoHandler::Handle(const BizRequest& req, MysqlClient& db) {
    BizResponse resp;
    resp.conn_id = req.conn_id;
    resp.trans_id = req.trans_id;
    resp.func_id = req.func_id;

    // 1) 校验 body 长度
    if (req.body_bytes.size() < sizeof(DeleteVideoReq)) {
        resp.err_code = "1002";  // bad packet/body
        resp.err_msg = "bad body";

        DeleteVideoResp out{};
        out.result = htonl(0);
        FillFixed(out.update_flowid, sizeof(out.update_flowid), "00000000000000000000000");
        resp.body_bytes.resize(sizeof(out));
        std::memcpy(resp.body_bytes.data(), &out, sizeof(out));
        return resp;
    }

    // 2) 解析入参（网络序转主机序）
    DeleteVideoReq in{};
    std::memcpy(&in, req.body_bytes.data(), sizeof(in));
    const uint32_t user_id = ntohl((uint32_t)in.user_id);
    const uint32_t video_id = ntohl((uint32_t)in.video_id);

    if (user_id == 0 || video_id == 0) {
        resp.err_code = "1002";
        resp.err_msg = "bad user/video id";

        DeleteVideoResp out{};
        out.result = htonl(0);
        FillFixed(out.update_flowid, sizeof(out.update_flowid), "00000000000000000000000");
        resp.body_bytes.resize(sizeof(out));
        std::memcpy(resp.body_bytes.data(), &out, sizeof(out));
        return resp;
    }

    // 3) 删除（幂等：不存在也视为成功）
    bool existed = false;
    if (!VideoDao::DeleteByUserVideo(db, (uint64_t)user_id, (uint64_t)video_id, existed)) {
        resp.err_code = "9000";
        resp.err_msg = "db err";

        DeleteVideoResp out{};
        out.result = htonl(0);
        FillFixed(out.update_flowid, sizeof(out.update_flowid), "00000000000000000000000");
        resp.body_bytes.resize(sizeof(out));
        std::memcpy(resp.body_bytes.data(), &out, sizeof(out));
        return resp;
    }

    // 4) 成功返回
    DeleteVideoResp out{};
    out.result = htonl(1);
    FillFixed(out.update_flowid, sizeof(out.update_flowid), NowFlowId23().c_str());

    resp.err_code = "0000";
    resp.err_msg = existed ? "deleted" : "already deleted";
    resp.body_bytes.resize(sizeof(out));
    std::memcpy(resp.body_bytes.data(), &out, sizeof(out));
    return resp;
}
