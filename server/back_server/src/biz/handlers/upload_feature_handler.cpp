#include "biz/handlers/upload_feature_handler.h"

#include "biz/error_codes.h"
#include "dao/feature_image_dao.h"
#include "protocol/protocol_bodies.h"

#include <arpa/inet.h>
#include <chrono>
#include <ctime>
#include <cstring>
#include <fstream>
#include <random>
#include <string>
#include <iostream>

#ifndef _WIN32
#include <sys/stat.h>
#include <unistd.h>
#endif

static std::string FixedToString(const char* p, size_t n) {
    size_t len = 0;
    while (len < n && p[len] != '\0') ++len;
    return std::string(p, p + len);
}

static std::string NowFlowId23() {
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

static bool MakeDirs(const std::string& dir) {
#ifdef _WIN32
    (void)dir; return true;
#else
    if (dir.empty()) return false;
    std::string cur; cur.reserve(dir.size());
    for (size_t i = 0; i < dir.size(); ++i) {
        cur.push_back(dir[i]);
        if (dir[i] == '/' && cur.size() > 1) ::mkdir(cur.c_str(), 0755);
    }
    if (::mkdir(dir.c_str(), 0755) == 0) return true;
    return errno == EEXIST;
#endif
}

BizResponse UploadFeatureHandler::Handle(const BizRequest& req, MysqlClient& db) {
    BizResponse resp;
    resp.conn_id = req.conn_id;
    resp.trans_id = req.trans_id;
    resp.func_id = req.func_id;

    if (req.body_bytes.size() < sizeof(UploadFeatureReqFixed)) {
        resp.err_code = BizErrorCode::kBadBody;
        resp.err_msg = "bad body";
        resp.body_bytes.resize(sizeof(UploadFeatureResp), 0);
        return resp;
    }

    UploadFeatureReqFixed in{};
    std::memcpy(&in, req.body_bytes.data(), sizeof(in));

    const uint32_t user_id = ntohl((uint32_t)in.user_id);
    const uint32_t video_id = ntohl((uint32_t)in.video_id);
    const uint32_t img_len = ntohl((uint32_t)in.img_len);

    if (user_id == 0 || video_id == 0 || img_len == 0) {
        resp.err_code = BizErrorCode::kBadBody;
        resp.err_msg = "bad id/len";
        resp.body_bytes.resize(sizeof(UploadFeatureResp), 0);
        return resp;
    }



    const size_t expect = sizeof(UploadFeatureReqFixed) + (size_t)img_len;
    std::cerr << "[2001] mismatch: got=" << req.body_bytes.size()
        << " expect=" << expect
        << " img_len=" << img_len
        << " fixed=" << sizeof(UploadFeatureReqFixed)
        << "\n";

    if (req.body_bytes.size() != expect) {
        resp.err_code = BizErrorCode::kBadBody;
        resp.err_msg = "len mismatch";
        resp.body_bytes.resize(sizeof(UploadFeatureResp), 0);
        return resp;
    }

    std::string now_time = FixedToString(in.now_time, sizeof(in.now_time));
    std::string img_fmt = FixedToString(in.img_fmt, sizeof(in.img_fmt));
    if (img_fmt.empty()) img_fmt = "JPG";

    const std::string flowid = NowFlowId23();
    if (now_time.empty()) now_time = flowid;

    const std::string root = "./data/feature_images";
    const std::string dir = root + "/u" + std::to_string(user_id) + "/v" + std::to_string(video_id);
    MakeDirs(dir);

    const std::string file_path = dir + "/" + flowid + "." + img_fmt;
    const uint8_t* img_bytes = req.body_bytes.data() + sizeof(UploadFeatureReqFixed);

    {   // 写文件
        std::ofstream ofs(file_path.c_str(), std::ios::binary);
        if (!ofs) {
            resp.err_code = BizErrorCode::kDbError;
            resp.err_msg = "file open fail";
            resp.body_bytes.resize(sizeof(UploadFeatureResp), 0);
            return resp;
        }
        ofs.write((const char*)img_bytes, (std::streamsize)img_len);
        if (!ofs.good()) {
            resp.err_code = BizErrorCode::kDbError;
            resp.err_msg = "file write fail";
            resp.body_bytes.resize(sizeof(UploadFeatureResp), 0);
            return resp;
        }
    }

    if (!FeatureImageDao::Insert(db,
        (uint64_t)user_id, (uint64_t)video_id,
        now_time, img_fmt, img_len, file_path,
        "", "", flowid)) {

        resp.err_code = BizErrorCode::kDbError;
        resp.err_msg = "db err";
        resp.body_bytes.resize(sizeof(UploadFeatureResp), 0);
        return resp;
    }

    UploadFeatureResp out{};
    out.result = htonl(1);
    FillFixed(out.update_flowid, sizeof(out.update_flowid), flowid.c_str());

    resp.err_code = BizErrorCode::kOk;
    resp.err_msg = "OK";
    resp.body_bytes.resize(sizeof(out));
    std::memcpy(resp.body_bytes.data(), &out, sizeof(out));
    return resp;
}