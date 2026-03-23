#include "app/front_app.h"
#include "ipc/ipc_envelope.h"
#include "protocol/protocol_codec.h"
#include "protocol/protocol_bodies.h"
#include <arpa/inet.h>
#include <cstring>
#include <unistd.h>
#include <chrono>
#include <iostream>
#include <fstream> 

static std::string FixedStr2(const char* buf, size_t n) {
    size_t end = n;
    while (end > 0 && buf[end - 1] == '\0') --end;
    return std::string(buf, buf + end);
}

static bool ReadFileAll(const std::string& path, std::vector<uint8_t>& out) {
    out.clear();
    std::ifstream ifs(path.c_str(), std::ios::binary);
    if (!ifs) return false;
    ifs.seekg(0, std::ios::end);
    std::streamoff n = ifs.tellg();
    if (n <= 0) return false;
    ifs.seekg(0, std::ios::beg);
    out.resize((size_t)n);
    ifs.read(reinterpret_cast<char*>(out.data()), n);
    return ifs.good();
}

FrontApp::FrontApp(const FrontConfig& cfg)
    : cfg_(cfg),
    mgr_(),
    pool_((size_t)cfg.workers),
    ipc_(),
    stats_(),
    rt_(&stats_),
    loop_(cfg.port, &mgr_, &pool_, &ipc_, &rt_,
        cfg.login_timeout_sec * 1000, cfg.heartbeat_timeout_sec*1000,
        cfg.kick_scan_tick_ms),
    resp_thread_(),
    rt_log_(),
    rt_thread_() {}



FrontApp::~FrontApp() {
    running_.store(false);
    if (resp_thread_.joinable()) resp_thread_.join();
    if (rt_thread_.joinable()) rt_thread_.join();
}

void FrontApp::RtLoop() {
    rt_log_.Init(log_dir_, "front_rt");
    char cwd[512] = { 0 };
    while (running_.load()) {
        //if (rt_.ConsumeDirty()) {
        //    rt_log_.WriteLine(rt_.DumpTopN((size_t)rt_topn_));
        //}
        bool dirty = rt_.ConsumeDirty();
        if (dirty) {
            rt_log_.WriteLine(rt_.DumpTopN((size_t)rt_topn_));
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(rt_interval_ms_));
    }
    //std::cout << "[DBG] RtLoop start running=" << running_.load() << "\n";

}

void FrontApp::Run() {
    // 1) 启动响应线程
    resp_thread_ = std::thread(&FrontApp::RespLoop, this);

    // 2) 启动实时日志线程
    rt_thread_ = std::thread(&FrontApp::RtLoop, this);

    // 3) 主线程跑 IO loop
    loop_.Run();

    running_.store(false);
}

static const std::string kLoginFuncId = "1001";
static const std::string kGetFeatureImageFuncId = "2004";

void FrontApp::RespLoop() {
    while (running_.load()) {
        std::vector<uint8_t> resp;
        if (!ipc_.WaitResp(resp)) continue;
        if (resp.size() < sizeof(IpcEnvelope)) continue;

        const IpcEnvelope* env = reinterpret_cast<const IpcEnvelope*>(resp.data());
        const uint8_t* payload = resp.data() + sizeof(IpcEnvelope);
        const uint32_t payload_len = env->payload_len;

        if (sizeof(IpcEnvelope) + payload_len > resp.size()) continue;

        auto conn = mgr_.Get(env->conn_id);
        if (!conn) continue;
        if (conn->conn_uid() != env->conn_uid) continue;

        // [MOD-2004] 特殊业务：2004 不直接转发后置 meta 包，而是读文件并分片下发
        bool handled_2004 = false;
        {
            std::vector<uint8_t> tmp(payload, payload + payload_len);
            DecodedPacket pkt;
            if (ProtocolCodec::TryDecodeOne(tmp, pkt)) {
                std::string func(pkt.func_id, pkt.func_id + 4);

                // 登录：保持原逻辑
                if (func == kLoginFuncId && pkt.body.size() >= sizeof(LoginResp)) {
                    LoginResp lr{};
                    std::memcpy(&lr, pkt.body.data(), sizeof(lr));
                    uint32_t login_ret = ntohl((uint32_t)lr.login_ret);
                    bool wire_ok = (std::memcmp(pkt.err_code, ErrorCode::kOk, 4) == 0);
                    bool login_ok = wire_ok && (login_ret == 1);
                    conn->SetLoggedIn(login_ok);
                }

                // 2004：后置返回 meta（GetFeatureImageMetaResp），前置读文件并分片 Encode 下发
                if (func == kGetFeatureImageFuncId &&
                    std::memcmp(pkt.err_code, ErrorCode::kOk, 4) == 0 &&
                    pkt.body.size() >= sizeof(GetFeatureImageMetaResp)) {

                    GetFeatureImageMetaResp meta{};
                    std::memcpy(&meta, pkt.body.data(), sizeof(meta));
                    int32_t ok = ntohl((uint32_t)meta.result);
                    int32_t img_len_db = ntohl((uint32_t)meta.img_len);
                    std::string img_path = FixedStr2(meta.img_path, sizeof(meta.img_path));

                    if (ok == 1 && img_len_db > 0 && !img_path.empty()) {
                        std::vector<uint8_t> img;
                        if (!ReadFileAll(img_path, img)) {
                            // 文件读失败：回错误响应（仍然 func=2004）
                            GetFeatureImageRespFixed rf{};
                            rf.result = htonl(0);
                            rf.img_len = htonl(0);
                            std::vector<uint8_t> body(sizeof(rf));
                            std::memcpy(body.data(), &rf, sizeof(rf));
                            std::vector<uint8_t> out_pkt = ProtocolCodec::Encode(
                                pkt.func_id,
                                body.data(), body.size(),
                                pkt.trans_id,
                                1, 1,
                                ErrorCode::kInternal,
                                "FILE_IO");
                            conn->AppendOut(out_pkt.data(), out_pkt.size());
                            handled_2004 = true;
                        }
                        else {
                            // 以真实文件大小为准（更可靠）
                            const uint32_t img_len = (uint32_t)img.size();

                            // 分片参数：单包 body 控制在 60000 左右，避免 packet_size 超 uint16
                            const size_t kMaxBody = 60000;
                            const size_t first_cap = (kMaxBody > sizeof(GetFeatureImageRespFixed))
                                ? (kMaxBody - sizeof(GetFeatureImageRespFixed))
                                : 0;

                            uint8_t sum = 1;
                            if (img_len > first_cap && first_cap > 0) {
                                uint32_t remain = img_len - (uint32_t)first_cap;
                                uint32_t more = (remain + (uint32_t)kMaxBody - 1) / (uint32_t)kMaxBody;
                                sum = (uint8_t)(1 + more);
                            }

                            // 1) 第1片：fixed + 首段 bytes
                            GetFeatureImageRespFixed rf{};
                            rf.result = htonl(1);
                            rf.img_len = htonl((int32_t)img_len);

                            size_t off = 0;
                            {
                                size_t take = std::min(first_cap, (size_t)img_len);
                                std::vector<uint8_t> body(sizeof(rf) + take);
                                std::memcpy(body.data(), &rf, sizeof(rf));
                                if (take) std::memcpy(body.data() + sizeof(rf), img.data(), take);

                                std::vector<uint8_t> out_pkt = ProtocolCodec::Encode(
                                    pkt.func_id,
                                    body.data(), body.size(),
                                    pkt.trans_id,
                                    1, sum,
                                    ErrorCode::kOk,
                                    "");
                                conn->AppendOut(out_pkt.data(), out_pkt.size());
                                off += take;
                            }

                            // 2) 后续片：纯 bytes
                            uint8_t seq = 2;
                            while (off < img_len) {
                                size_t take = std::min(kMaxBody, (size_t)img_len - off);
                                std::vector<uint8_t> out_pkt = ProtocolCodec::Encode(
                                    pkt.func_id,
                                    img.data() + off, take,
                                    pkt.trans_id,
                                    seq, sum,
                                    ErrorCode::kOk,
                                    "");
                                conn->AppendOut(out_pkt.data(), out_pkt.size());
                                off += take;
                                ++seq;
                            }

                            handled_2004 = true;
                        }
                    }
                }
            }
        }

        // 非 2004 或未处理：走原逻辑直接转发
        if (!handled_2004) {
            conn->AppendOut(payload, payload_len);
        }

        //响应线程只通知 IO 线程，由 IO 线程统一 epoll_ctl
        loop_.NotifyWrite(env->conn_id);
    }
}