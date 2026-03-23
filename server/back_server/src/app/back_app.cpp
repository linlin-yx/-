#include "app/back_app.h"

#include "biz/handlers/login_handler.h"
#include "biz/handlers/upload_video_meta_handler.h"
#include "biz/handlers/get_video_list_handler.h"
#include "biz/handlers/delete_video_handler.h"
#include "biz/handlers/upload_play_info_handler.h"
#include "biz/handlers/get_play_record_handler.h"
#include "biz/handlers/send_sms_code_handler.h"
#include "biz/handlers/register_handler.h"

#include "biz/handlers/upload_feature_handler.h"
#include "biz/handlers/get_feature_image_list_handler.h"
#include "biz/handlers/get_feature_image_handler.h"
#include "biz/handlers/heartbeat_handler.h" 

#include "dao/biz_log_dao.h"

#include "ipc/ipc_envelope.h"
#include "protocol/proto_ipc.h"
#include "protocol/protocol_codec.h"
#include "protocol/protocol_bodies.h"
#include "protocol/protocol_shared.h"
#include "dao/biz_stats_dao.h"
#include "dao/trans_dedup_dao.h"
#include <ctime>
#include <unordered_map>
#include <cstdlib>
#include <atomic>                  
#include <thread>                                   
#include <arpa/inet.h>
#include <chrono>
#include <cstring>
#include <iostream>
#include <vector>

static inline bool FuncEq(const char f[4], const char* lit4) {
    return std::memcmp(f, lit4, 4) == 0;
}

static inline bool NeedStrongDedup(const std::string& func_id) {
    return func_id == "2010" || func_id == "2021" || func_id == "2022" || func_id == "2001";
}

// 从请求 body 提取 user_id（前 4 字节网络序）
// 适用：2010/2021/2022
static inline bool TryExtractUserId(const std::vector<uint8_t>& body, uint64_t& out_uid) {
    if (body.size() < 4) return false;
    uint32_t net = 0;
    std::memcpy(&net, body.data(), 4);
    out_uid = static_cast<uint64_t>(ntohl(net));
    return true;
}


static void MakeErrCode4(const std::string& s, char out[4]) {
    out[0] = '0'; out[1] = '0'; out[2] = '0'; out[3] = '0';
    for (size_t i = 0; i < 4 && i < s.size(); ++i) out[i] = s[i];
}

static std::string NowMinuteTs() {
    std::time_t t = std::time(nullptr);
    std::tm tm{};
#if defined(_WIN32)
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    tm.tm_sec = 0;
    char buf[20] = { 0 };
    std::strftime(buf, sizeof(buf), "%F %T", &tm); // "YYYY-MM-DD HH:MM:00"
    return std::string(buf);
}

static std::string NowDay() {
    std::time_t t = std::time(nullptr);
    std::tm tm{};
#if defined(_WIN32)
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    char buf[11] = { 0 };
    std::strftime(buf, sizeof(buf), "%F", &tm); // "YYYY-MM-DD"
    return std::string(buf);
}

struct MinuteAgg {
    // func_id -> row
    std::unordered_map<std::string, BizStatsRow> by_func;
    BizStatsRow global; // func_id="ALL0"

    bool empty() const {
        if (global.req_cnt || global.resp_cnt || global.db_err_cnt || global.tick_cnt) return false;
        for (auto& kv : by_func) {
            const BizStatsRow& r = kv.second;
            if (r.req_cnt || r.resp_cnt || r.db_err_cnt) return false;
        }
        return true;
    }

    void clear() {
        by_func.clear();
        global = BizStatsRow{};
        global.func_id = "ALL0";
    }

    std::vector<BizStatsRow> ToRows() const {
        std::vector<BizStatsRow> rows;
        rows.reserve(by_func.size() + 1);
        rows.push_back(global);
        for (auto& kv : by_func) rows.push_back(kv.second);
        return rows;
    }

    void Merge(const BackRtStats::DeltaSnapshot& s) {
        // global
        global.func_id = "ALL0";
        global.req_cnt += s.req_total;
        global.resp_cnt += s.resp_total;
        global.ok_cnt += s.ok_total;
        global.fail_cnt += s.fail_total;
        global.db_err_cnt += s.db_err_total;
        global.login_ok_cnt += s.login_ok_total;

        // active conns 指标：对分钟聚合存 sum/max/tick_cnt（只对 global）
        global.active_conns_sum += s.active_conns;
        if (s.active_conns > global.active_conns_max) global.active_conns_max = s.active_conns;
        global.tick_cnt += 1;

        // per func
        for (const auto& fd : s.funcs) {
            BizStatsRow& r = by_func[fd.func_id];
            r.func_id = fd.func_id;
            r.req_cnt += fd.req;
            r.resp_cnt += fd.resp;
            r.ok_cnt += fd.ok;
            r.fail_cnt += fd.fail;
            r.total_cost_ms += fd.total_cost_ms;

            // 登录成功：对 func=1001 的行也记一份（更方便查）
            if (fd.func_id == "1001") r.login_ok_cnt += fd.ok;
        }
    }
};


BackApp::BackApp(size_t worker_threads)
    : ipc_(),
    pool_(worker_threads),
    factory_(),
    db_pool_(),
    db_cfg_() {
    InitFactory();

    db_cfg_.host = "127.0.0.1";
    db_cfg_.port = 3306;
    db_cfg_.user = "root";
    db_cfg_.pass = "Password_123";
    db_cfg_.db = "OMO250704";

    const size_t pool_size = (worker_threads < 4) ? 4 : worker_threads;

    if (!db_pool_.Init(db_cfg_, pool_size)) {
        std::cout << "[BACK] db pool init failed\n";
    }
    else {
        std::cout << "[BACK] db pool init ok\n";
    }

    BizLogPolicy::Config lc;

    const char* mode = std::getenv("BIZLOG_MODE");
    std::string m = mode ? mode : "";

    if (m == "none") lc.mode = BizLogPolicy::Mode::kNone;
    else if (m == "full") lc.mode = BizLogPolicy::Mode::kFull;
    else if (m == "error_only") lc.mode = BizLogPolicy::Mode::kErrorOnly;
    else if (m == "sample") lc.mode = BizLogPolicy::Mode::kSample;
    else lc.mode = BizLogPolicy::Mode::kFull; // 默认

    const char* spm = std::getenv("BIZLOG_SAMPLE_PER_MILLE");
    if (spm) {
        int v = std::atoi(spm);
        if (v < 0) v = 0;
        if (v > 1000) v = 1000;
        lc.sample_per_mille = (uint32_t)v;
    }

    lc.always_log_errors = true;

    log_policy_.SetConfig(lc);

    std::cout << "[BACK] biz_logs policy="
        << (int)lc.mode
        << " sample_per_mille=" << lc.sample_per_mille
        << " always_log_errors=" << (lc.always_log_errors ? 1 : 0)
        << "\n";

    // 统计线程：每5秒打印+聚合；分钟变化时落库（UPSERT）
    rt_thread_ = std::thread([this] {
        const int kPrintSec = 5;
        const size_t kTopN = 20;

        MinuteAgg agg;
        agg.clear();

        std::string cur_minute = NowMinuteTs();
        std::string cur_day = NowDay();

        while (running_.load()) {
            std::this_thread::sleep_for(std::chrono::seconds(kPrintSec));

            // 取一次 delta（只 reset 一次）
            BackRtStats::DeltaSnapshot snap = rt_stats_.SnapshotAndReset();

            // 打印
            const std::string text = BackRtStats::FormatText(snap, kPrintSec, kTopN);
            if (!text.empty()) std::cout << text;

            // 没有数据也要判断分钟变化（但无数据不落库）
            const std::string now_minute = NowMinuteTs();
            const std::string now_day = NowDay();

            // 如果跨分钟：先把上一分钟累计落库，然后切换桶
            if (now_minute != cur_minute) {
                if (!agg.empty()) {
                    auto guard = db_pool_.Acquire();
                    MysqlClient& db = *guard;

                    const std::vector<BizStatsRow> rows = agg.ToRows();

                    if (!BizStatsDao::UpsertMinute(db, cur_minute, rows)) {
                        std::cout << "[BACK][STATS] upsert minute failed: " << db.LastError() << "\n";
                    }
                    if (!BizStatsDao::UpsertDaily(db, cur_day, rows)) {
                        std::cout << "[BACK][STATS] upsert daily failed: " << db.LastError() << "\n";
                    }
                }
                agg.clear();
                cur_minute = now_minute;
                cur_day = now_day;
            }

            // 把本次 delta 合并到当前分钟
            agg.Merge(snap);
        }
        });
    rt_thread_.detach();

}

void BackApp::InitFactory() {
    factory_.Register("0001", [] { return std::unique_ptr<IHandler>(new HeartbeatHandler()); });
    factory_.Register("1001", [] { return std::unique_ptr<IHandler>(new LoginHandler()); });
    factory_.Register("2021", [] { return std::unique_ptr<IHandler>(new UploadVideoMetaHandler()); });
    factory_.Register("2020", [] { return std::unique_ptr<IHandler>(new GetVideoListHandler()); });
    factory_.Register("2022", [] { return std::unique_ptr<IHandler>(new DeleteVideoHandler()); });
    factory_.Register("2010", [] { return std::unique_ptr<IHandler>(new UploadPlayInfoHandler()); });
    factory_.Register("2002", [] { return std::unique_ptr<IHandler>(new GetPlayRecordHandler()); });
    factory_.Register("1003", [] { return std::unique_ptr<IHandler>(new SendSmsCodeHandler()); });
    factory_.Register("1002", [] { return std::unique_ptr<IHandler>(new RegisterHandler()); });
    factory_.Register("2001", [] { return std::unique_ptr<IHandler>(new UploadFeatureHandler()); });
    factory_.Register("2003", [] { return std::unique_ptr<IHandler>(new GetFeatureImageListHandler()); });
    factory_.Register("2004", [] { return std::unique_ptr<IHandler>(new GetFeatureImageHandler()); });

}

void BackApp::ProcessOne(uint32_t req_slot_idx) {
    std::vector<uint8_t> in;
    if (!ipc_.ReadReq(req_slot_idx, in)) return;
    if (in.size() < sizeof(IpcEnvelope)) return;

    const IpcEnvelope* env = reinterpret_cast<const IpcEnvelope*>(in.data());
    const uint8_t* payload = in.data() + sizeof(IpcEnvelope);
    if (sizeof(IpcEnvelope) + env->payload_len > in.size()) return;

    std::vector<uint8_t> proto_ipc(payload, payload + env->payload_len);

    ProtoIpcHeader h{};
    const uint8_t* body_ptr = nullptr;
    if (!ParseProtoIpcPayload(proto_ipc, h, body_ptr)) return;

    const std::string func_id(h.func_id, h.func_id + kFuncIdLen);

    // 2001 分片重组：未齐则回空 payload 释放 slot；齐了用 full_body 继续业务
    std::vector<uint8_t> full_body_holder;
    const uint8_t* use_body_ptr = body_ptr;
    uint32_t use_body_len = h.body_len;

    if (func_id == "2001" && h.packet_sum > 1) {
        uint32_t func_u32 = 0;
        std::memcpy(&func_u32, h.func_id, 4);

        FragReassembler::Key key{};
        key.conn_id = env->conn_id;
        key.conn_uid = env->conn_uid;
        key.func_u32 = func_u32;
        key.trans_id = h.trans_id;

        const char* ferr = "";
        auto r = frag_.Push(key, h.packet_seq, h.packet_sum,
            body_ptr, h.body_len,
            full_body_holder, ferr);

        if (r == FragReassembler::Result::kNeedMore) {
            // 回空 payload：Front 端应当 ignore（payload_len==0）
            IpcEnvelope out_env{};
            out_env.conn_id = env->conn_id;
            out_env.conn_uid = env->conn_uid;
            out_env.payload_len = 0;
            ipc_.SendResp(req_slot_idx, (const uint8_t*)&out_env, sizeof(out_env));
            return;
        }

        if (r == FragReassembler::Result::kError) {
            char ec4[4];
            MakeErrCode4("0400", ec4);
            std::vector<uint8_t> pkt = ProtocolCodec::Encode(
                h.func_id,
                nullptr, 0,
                h.trans_id,
                h.packet_seq,
                h.packet_sum,
                ec4,
                (ferr && *ferr) ? ferr : "frag error");

            IpcEnvelope out_env{};
            out_env.conn_id = env->conn_id;
            out_env.conn_uid = env->conn_uid;
            out_env.payload_len = (uint32_t)pkt.size();

            std::vector<uint8_t> out(sizeof(IpcEnvelope) + pkt.size());
            std::memcpy(out.data(), &out_env, sizeof(IpcEnvelope));
            std::memcpy(out.data() + sizeof(IpcEnvelope), pkt.data(), pkt.size());
            ipc_.SendResp(req_slot_idx, out.data(), (uint32_t)out.size());
            return;
        }

        // 使用拼好的 full body
        use_body_ptr = full_body_holder.data();
        use_body_len = (uint32_t)full_body_holder.size();
    }
    rt_stats_.OnRequest(func_id, (int)env->conn_id);

    // 每个请求只占用 1 条连接（日志 + 业务）
    auto db_guard = db_pool_.Acquire();
    MysqlClient& db = *db_guard;

    BizRequest req;
    req.conn_id = env->conn_id;
    req.trans_id = h.trans_id;
    req.func_id = func_id;
    req.client_ip = std::string(h.client_ip);
    /*req.body_bytes.assign(body_ptr, body_ptr + h.body_len);*/
    req.body_bytes.assign(use_body_ptr, use_body_ptr + use_body_len);

    // ========= 强幂等去重（并发安全）=========
    const bool need_dedup = NeedStrongDedup(req.func_id);

    uint64_t dedup_user_id = 0;
    bool has_dedup_key = false;
    if (need_dedup) {
        has_dedup_key = TryExtractUserId(req.body_bytes, dedup_user_id);
        if (!has_dedup_key) {
            std::cout << "[BACK] dedup key missing (body<4) func_id=" << req.func_id
                << " trans_id=" << req.trans_id << "\n";
        }
    }

    // 最终要回给前置的 pkt
    std::vector<uint8_t> final_pkt;
    std::string final_err_code = "0000";
    int cost_ms = 0;
    bool dedup_follower = false;

    if (need_dedup && has_dedup_key) {
        bool acquired = false;
        if (!TransDedupDao::TryAcquire(db, dedup_user_id, req.trans_id, req.func_id, acquired)) {
            rt_stats_.OnDbError();
            std::cout << "[BACK] dedup TryAcquire failed: " << db.LastError()
                << " func_id=" << req.func_id
                << " trans_id=" << req.trans_id << "\n";
            // DB 异常时：降级为“不中断业务”，继续走 handler（但幂等不保证）
            // 如果你更严格，也可以直接返回 0503
        }
        else if (!acquired) {
            // follower：等待 leader 写入最终结果（避免重复执行 handler 副作用）
            dedup_follower = true;

            std::string cached_code;
            std::string cached_pkt_bytes;
            bool done = false;

            // 等待最多 1s：20 * 50ms（可按需要调大）
            for (int i = 0; i < 20; ++i) {
                if (!TransDedupDao::GetResult(db, dedup_user_id, req.trans_id,
                    cached_code, cached_pkt_bytes, done)) {
                    rt_stats_.OnDbError();
                    std::cout << "[BACK] dedup GetResult failed: " << db.LastError()
                        << " func_id=" << req.func_id
                        << " trans_id=" << req.trans_id << "\n";
                    break;
                }
                if (done && !cached_pkt_bytes.empty()) {
                    final_err_code = cached_code;
                    final_pkt.assign(cached_pkt_bytes.begin(), cached_pkt_bytes.end());
                    cost_ms = 0;

                    rt_stats_.OnResponse(func_id, final_err_code, cost_ms);

                    // follower：不写 BizLog（避免重复计数）
                    IpcEnvelope out_env{};
                    out_env.conn_id = env->conn_id;
                    out_env.conn_uid = env->conn_uid;
                    out_env.payload_len = static_cast<uint32_t>(final_pkt.size());

                    std::vector<uint8_t> out(sizeof(IpcEnvelope) + final_pkt.size());
                    std::memcpy(out.data(), &out_env, sizeof(IpcEnvelope));
                    std::memcpy(out.data() + sizeof(IpcEnvelope), final_pkt.data(), final_pkt.size());
                    ipc_.SendResp(req_slot_idx, out.data(), static_cast<uint32_t>(out.size()));

                    std::cout << "[BACK] DEDUP_HIT(follower) conn_id=" << env->conn_id
                        << " func_id=" << func_id
                        << " trans_id=" << req.trans_id
                        << " err_code=" << final_err_code
                        << "\n";
                    return;
                }

                std::this_thread::sleep_for(std::chrono::milliseconds(50));
            }

            // 超时：返回 0503（服务繁忙/幂等处理中）
            BizResponse br_timeout;
            br_timeout.err_code = "0503";
            br_timeout.err_msg = "dedup pending timeout";
            br_timeout.body_bytes.clear();

            char err_code4[4];
            MakeErrCode4(br_timeout.err_code, err_code4);

            final_pkt = ProtocolCodec::Encode(
                h.func_id,
                nullptr, 0,
                req.trans_id,
                h.packet_seq,
                h.packet_sum,
                err_code4,
                br_timeout.err_msg.c_str());

            final_err_code = br_timeout.err_code;
            cost_ms = 0;
            rt_stats_.OnResponse(func_id, final_err_code, cost_ms);

            IpcEnvelope out_env{};
            out_env.conn_id = env->conn_id;
            out_env.conn_uid = env->conn_uid;
            out_env.payload_len = static_cast<uint32_t>(final_pkt.size());

            std::vector<uint8_t> out(sizeof(IpcEnvelope) + final_pkt.size());
            std::memcpy(out.data(), &out_env, sizeof(IpcEnvelope));
            std::memcpy(out.data() + sizeof(IpcEnvelope), final_pkt.data(), final_pkt.size());
            ipc_.SendResp(req_slot_idx, out.data(), static_cast<uint32_t>(out.size()));

            std::cout << "[BACK] DEDUP_TIMEOUT conn_id=" << env->conn_id
                << " func_id=" << func_id
                << " trans_id=" << req.trans_id
                << " err_code=" << final_err_code
                << "\n";
            return;
        }
        // acquired=true：leader 继续往下走（会执行 handler，并在最后 UpdateResult）
    }

    // ===== 请求日志 direction=0（按策略写）=====
    // 注意：follower 已经 return 了；leader/普通请求才会到这里
    if (log_policy_.ShouldWriteReq()) {
        if (!BizLogDao::Insert(db,
            /*has_user_id*/false, 0,
            /*has_trans_id*/true, req.trans_id,
            req.func_id,
            /*direction*/0,
            /*result_code*/"0000",
            /*has_cost_ms*/false, 0,
            "ip=" + req.client_ip)) {
            rt_stats_.OnDbError();
            std::cout << "[BACK] insert request log failed: " << db.LastError() << "\n";
        }
    }

    auto t0 = std::chrono::steady_clock::now();

    auto handler = factory_.Create(req.func_id);
    BizResponse br = handler->Handle(req, db);

    auto t1 = std::chrono::steady_clock::now();
    cost_ms =
        (int)std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();

    // ===== Encode 回前置（先生成最终 pkt）=====
    char err_code4[4];
    MakeErrCode4(br.err_code, err_code4);

    final_pkt = ProtocolCodec::Encode(
        h.func_id,
        br.body_bytes.empty() ? nullptr : br.body_bytes.data(),
        br.body_bytes.size(),
        req.trans_id,
        h.packet_seq,
        h.packet_sum,
        err_code4,
        br.err_msg.c_str());

    final_err_code = br.err_code;

    // leader：写入最终结果（缓存完整 pkt），完成幂等闭环
    if (need_dedup && has_dedup_key && !dedup_follower) {
        const std::string pkt_bytes(reinterpret_cast<const char*>(final_pkt.data()), final_pkt.size());
        if (!TransDedupDao::UpdateResult(db, dedup_user_id, req.trans_id, final_err_code, pkt_bytes)) {
            rt_stats_.OnDbError();
            std::cout << "[BACK] dedup UpdateResult failed: " << db.LastError()
                << " func_id=" << req.func_id
                << " trans_id=" << req.trans_id << "\n";
            // 更新失败不影响本次响应下发，但会影响后续 follower 命中
        }
    }

    //统计：完成响应（含 avg_ms 所需 cost_ms）
    rt_stats_.OnResponse(func_id, final_err_code, cost_ms);

    // ===== 应答日志 direction=1 =====
    bool has_user_id = false;
    uint64_t user_id = 0;

    // 登录应答可从 LoginResp 提取 user_id（后续其它业务再按协议扩展）
    if (func_id == "1001" && br.body_bytes.size() >= sizeof(LoginResp)) {
        LoginResp lr{};
        std::memcpy(&lr, br.body_bytes.data(), sizeof(lr));
        user_id = (uint64_t)ntohl(lr.user_id);
        has_user_id = (user_id != 0);
    }

    // ===== 应答日志 direction=1（按策略写）=====
    if (log_policy_.ShouldWriteResp(final_err_code)) {
        if (!BizLogDao::Insert(db,
            has_user_id, user_id,
            /*has_trans_id*/true, req.trans_id,
            req.func_id,
            /*direction*/1,
            final_err_code,
            /*has_cost_ms*/true, cost_ms,
            br.err_msg)) {
            rt_stats_.OnDbError();
            std::cout << "[BACK] insert response log failed: " << db.LastError() << "\n";
        }
    }

    IpcEnvelope out_env{};
    out_env.conn_id = env->conn_id;
    out_env.conn_uid = env->conn_uid;
    out_env.payload_len = static_cast<uint32_t>(final_pkt.size());

    std::vector<uint8_t> out(sizeof(IpcEnvelope) + final_pkt.size());
    std::memcpy(out.data(), &out_env, sizeof(IpcEnvelope));
    std::memcpy(out.data() + sizeof(IpcEnvelope), final_pkt.data(), final_pkt.size());

    ipc_.SendResp(req_slot_idx, out.data(), static_cast<uint32_t>(out.size()));

    std::cout << "[BACK] handled conn_id=" << env->conn_id
        << " func_id=" << func_id
        << " trans_id=" << req.trans_id
        << " body_len=" << h.body_len
        << " err_code=" << final_err_code
        << " cost_ms=" << cost_ms
        << "\n";
}

void BackApp::Run() {
    std::cout << "[BACK] back_server started (Step13).\n";
    while (true) {
        uint32_t req_slot_idx = 0;
        if (!ipc_.RecvReq(req_slot_idx)) continue;

        //2001 分片：非最后分片同步处理，避免线程池乱序导致“最后分片先执行”
        {
            std::vector<uint8_t> in;
            if (ipc_.ReadReq(req_slot_idx, in) && in.size() >= sizeof(IpcEnvelope)) {
                const IpcEnvelope* env = reinterpret_cast<const IpcEnvelope*>(in.data());
                const uint8_t* payload = in.data() + sizeof(IpcEnvelope);
                if (sizeof(IpcEnvelope) + env->payload_len <= in.size()) {
                    std::vector<uint8_t> proto_ipc(payload, payload + env->payload_len);
                    ProtoIpcHeader h{};
                    const uint8_t* body_ptr = nullptr;
                    if (ParseProtoIpcPayload(proto_ipc, h, body_ptr)) {
                        const std::string func_id(h.func_id, h.func_id + kFuncIdLen);
                        if (func_id == "2001" && h.packet_sum > 1 && h.packet_seq < h.packet_sum) {
                            ProcessOne(req_slot_idx);
                            continue;
                        }
                    }
                }
            }
        }
        pool_.Submit([this, req_slot_idx]() { ProcessOne(req_slot_idx); });
    }
}
