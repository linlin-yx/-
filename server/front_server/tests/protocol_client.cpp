#include "protocol/protocol_codec.h"
#include "protocol/protocol_bodies.h"

#include <arpa/inet.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <errno.h>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <fstream>
#include <cctype>
#include <fstream>  

// ------------------ IO helpers ------------------
static bool SendAll(int fd, const uint8_t* data, size_t len) {
    size_t sent = 0;
    while (sent < len) {
        ssize_t n = ::send(fd, data + sent, len - sent, 0);
        if (n < 0) {
            if (errno == EINTR) continue;
            return false;
        }
        if (n == 0) return false;
        sent += static_cast<size_t>(n);
    }
    return true;
}

static bool ReadSome(int fd, std::vector<uint8_t>& in) {
    uint8_t buf[4096];
    ssize_t n = ::recv(fd, buf, sizeof(buf), 0);
    if (n <= 0) return false;
    in.insert(in.end(), buf, buf + n);
    return true;
}

// [MOD] 复用 in 缓冲，避免多包连读时丢掉后续包头
static bool RecvOnePacket(int fd, std::vector<uint8_t>& in, DecodedPacket& out_pkt, int timeout_ms = 2000) {
    auto start = std::chrono::steady_clock::now();

    while (true) {
        if (ProtocolCodec::TryDecodeOne(in, out_pkt)) return true;

        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(fd, &rfds);

        auto now = std::chrono::steady_clock::now();
        int spent = (int)std::chrono::duration_cast<std::chrono::milliseconds>(now - start).count();
        int left = timeout_ms - spent;
        if (left <= 0) return false;

        timeval tv{};
        tv.tv_sec = left / 1000;
        tv.tv_usec = (left % 1000) * 1000;

        int rc = ::select(fd + 1, &rfds, nullptr, nullptr, &tv);
        if (rc <= 0) return false;

        if (!ReadSome(fd, in)) return false;
    }
}

static int ConnectTo(const std::string& ip, int port) {
    int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return -1;

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<uint16_t>(port));
    if (::inet_pton(AF_INET, ip.c_str(), &addr.sin_addr) != 1) {
        ::close(fd);
        return -1;
    }
    if (::connect(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
        ::close(fd);
        return -1;
    }
    return fd;
}

static std::string SafeStr(const char* buf, size_t maxlen) {
    size_t n = 0;
    while (n < maxlen && buf[n] != '\0') ++n;
    return std::string(buf, buf + n);
}

// 固定长度 char[]（可能没有 '\0'）的安全转 string：跳过尾部 0
static std::string FixedStr(const char* buf, size_t n) {
    size_t end = n;
    while (end > 0 && buf[end - 1] == '\0') --end;
    return std::string(buf, buf + end);
}

static std::string NowTs14() {
    std::time_t t = std::time(nullptr);
    std::tm tmv{};
    localtime_r(&t, &tmv);
    char buf[32]{ 0 };
    std::strftime(buf, sizeof(buf), "%Y%m%d%H%M%S", &tmv);
    return std::string(buf, buf + 14);
}

static std::string NowTime19() {
    std::time_t t = std::time(nullptr);
    std::tm tmv{};
    localtime_r(&t, &tmv);
    char buf[64]{ 0 };
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tmv);
    return std::string(buf);
}

static void PrintPkt(const DecodedPacket& pkt) {
    std::cout << "[RESP] func_id=" << std::string(pkt.func_id, pkt.func_id + 4)
        << " trans_id=" << pkt.trans_id
        << " seq=" << (int)pkt.packet_seq << "/" << (int)pkt.packet_sum   // [ADD]
        << " err_code=" << std::string(pkt.err_code, pkt.err_code + 4)
        << " err_msg=" << SafeStr(pkt.err_msg, kErrMsgLen)
        << " body_len=" << pkt.body.size()
        << "\n";
}
static std::vector<uint8_t> EncodePkt(const char func_id[4],
    const void* body, size_t body_len,
    uint32_t trans_id,
    uint8_t seq = 1, uint8_t sum = 1) {
    return ProtocolCodec::Encode(
        func_id,
        body_len ? reinterpret_cast<const uint8_t*>(body) : nullptr,
        body_len,
        trans_id,
        seq, sum,
        ErrorCode::kOk,
        ""
    );
}

// 依据图片 magic 选择后缀
static std::string GuessExtByMagic(const std::vector<uint8_t>& img) {
    if (img.size() >= 2 && img[0] == 0xFF && img[1] == 0xD8) return ".jpg";
    static const uint8_t kPngSig[8] = { 0x89,'P','N','G','\r','\n',0x1A,'\n' };
    if (img.size() >= 8 && std::memcmp(img.data(), kPngSig, 8) == 0) return ".png";
    return ".bin";
}

static bool WriteFileAll(const std::string& path, const std::vector<uint8_t>& data) {
    std::ofstream ofs(path.c_str(), std::ios::binary);
    if (!ofs) return false;
    ofs.write(reinterpret_cast<const char*>(data.data()), (std::streamsize)data.size());
    return ofs.good();
}

// ------------------ State ------------------
struct ClientState {
    std::string ip = "127.0.0.1";
    int port = 9500;
    int fd = -1;

    uint32_t trans_id = 20000;

    uint32_t user_id = 0;
    uint32_t last_video_id = 0;

    std::string username = "19959492063";
    // 默认密码：123456 的 md5（你要求）
    std::string pwd_md5 = "e10adc3949ba59abbe56e057f20f883e";

    // 注册手机号（真实短信请改成自己的真实手机号）
    std::string mobile = "";

    // 发送短信后（MOCK模式）服务端可能回填 debug_code（6位）
    std::string last_sms_code6;

    std::string last_feature_flowid;  // [MOD-C2]

    //ClientState 增加持久 rx buffer，避免丢包
    std::vector<uint8_t> rxbuf;

    uint32_t NextTrans() { return trans_id++; }
};

static bool EnsureConnected(ClientState& st) {
    if (st.fd >= 0) return true;
    st.fd = ConnectTo(st.ip, st.port);
    if (st.fd < 0) {
        std::cout << "[ERR] connect failed: " << st.ip << ":" << st.port << "\n";
        return false;
    }
    std::cout << "[OK] connected: " << st.ip << ":" << st.port << "\n";
    return true;
}

static bool SendAndRecv(ClientState& st, const std::vector<uint8_t>& pkt, DecodedPacket& resp) {
    if (!EnsureConnected(st)) return false;
    if (!SendAll(st.fd, pkt.data(), pkt.size())) return false;
    if (!RecvOnePacket(st.fd, st.rxbuf, resp)) return false;   // [MOD]
    return true;
}
static void PrintState(const ClientState& st) {
    std::cout << "[STATE] user_id=" << st.user_id
        << " last_video_id=" << st.last_video_id
        << " trans_id(next)=" << st.trans_id
        << " mobile=" << st.mobile
        << " username=" << st.username
        << " server=" << st.ip << ":" << st.port
        << " last_feature_flowid=" << st.last_feature_flowid   // [MOD-C2]
        << "\n";
}

// ------------------ Auto Assert Framework ------------------
struct StepResult {
    std::string name;
    bool pass = false;
    std::string reason;
    int cost_ms = 0;
};

static inline int NowMs() {
    auto t = std::chrono::steady_clock::now().time_since_epoch();
    return (int)std::chrono::duration_cast<std::chrono::milliseconds>(t).count();
}

static inline bool ErrOk(const DecodedPacket& pkt) {
    return std::memcmp(pkt.err_code, ErrorCode::kOk, 4) == 0;
}

static inline std::string ErrCodeStr(const DecodedPacket& pkt) {
    return std::string(pkt.err_code, pkt.err_code + 4);
}

static StepResult MakePass(const std::string& name, int cost_ms) {
    StepResult r;
    r.name = name;
    r.pass = true;
    r.cost_ms = cost_ms;
    return r;
}

static StepResult MakeFail(const std::string& name, const std::string& reason, int cost_ms) {
    StepResult r;
    r.name = name;
    r.pass = false;
    r.reason = reason;
    r.cost_ms = cost_ms;
    return r;
}

static void PrintStep(const StepResult& r) {
    std::cout << (r.pass ? "[PASS] " : "[FAIL] ")
        << r.name << " (" << r.cost_ms << "ms)";
    if (!r.pass) std::cout << " reason=" << r.reason;
    std::cout << "\n";
}

static void PrintSummary(const std::vector<StepResult>& rs) {
    int pass = 0, fail = 0, total_ms = 0;
    for (auto& r : rs) {
        total_ms += r.cost_ms;
        if (r.pass) ++pass;
        else ++fail;
    }
    std::cout << "\n========== TEST SUMMARY ==========\n";
    std::cout << "PASS=" << pass << " FAIL=" << fail << " TOTAL_MS=" << total_ms << "\n";
    for (auto& r : rs) PrintStep(r);
    std::cout << "==================================\n";
}


// ------------------ Helpers for 2001/2003 ------------------
static std::string TrimInput(std::string s) {
    s.erase(std::remove_if(s.begin(), s.end(),
        [](unsigned char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }), s.end());
    return s;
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

static std::string Upper4(std::string s) {
    for (auto& c : s) c = (char)std::toupper((unsigned char)c);
    if (s.size() > 4) s.resize(4);
    return s;
}

static std::string GuessImgFmt(const std::string& path, const std::string& hint) {
    std::string h = Upper4(TrimInput(hint));
    if (!h.empty()) return h;

    auto pos = path.find_last_of('.');
    if (pos == std::string::npos) return "JPG";
    std::string ext = path.substr(pos + 1);
    for (auto& c : ext) c = (char)std::tolower((unsigned char)c);

    if (ext == "png") return "PNG";
    if (ext == "jpg" || ext == "jpeg") return "JPG";
    return "JPG";
}

// now_time[23]：用 19 + ".000" => 23
static std::string NowTime23() {
    return NowTime19() + ".000";
}

// ------------------ Steps (auto data + auto assert) ------------------
static StepResult StepLogin(ClientState& st) {
    const std::string step = "1001 Login";
    int t0 = NowMs();

    LoginReq req{};
    FillFixed(req.soft_ver, sizeof(req.soft_ver), "010001");
    FillFixed(req.username, sizeof(req.username), st.username.c_str());
    std::memset(req.pwd_md5, 0, sizeof(req.pwd_md5));
    std::memcpy(req.pwd_md5, st.pwd_md5.data(), std::min<size_t>(32, st.pwd_md5.size()));

    auto pkt = EncodePkt(kFuncLogin, &req, sizeof(req), st.NextTrans());

    DecodedPacket resp;
    if (!SendAndRecv(st, pkt, resp)) return MakeFail(step, "io send/recv failed", NowMs() - t0);
    PrintPkt(resp);

    if (!ErrOk(resp)) return MakeFail(step, "err_code=" + ErrCodeStr(resp), NowMs() - t0);
    if (resp.body.size() < sizeof(LoginResp)) return MakeFail(step, "body too small for LoginResp", NowMs() - t0);

    LoginResp lr{};
    std::memcpy(&lr, resp.body.data(), sizeof(lr));
    uint32_t uid = ntohl((uint32_t)lr.user_id);
    uint32_t ok = ntohl((uint32_t)lr.login_ret);

    if (ok != 1 || uid == 0) {
        std::ostringstream oss;
        oss << "login_ret=" << ok << " user_id=" << uid;
        return MakeFail(step, oss.str(), NowMs() - t0);
    }
    st.user_id = uid;
    return MakePass(step, NowMs() - t0);
}

static StepResult StepHeartbeat(ClientState& st) {
    const std::string step = "0001 Heartbeat";
    int t0 = NowMs();

    HeartbeatReq req{};
    req.user_id = htonl(st.user_id);
    const std::string ts = NowTs14();
    std::memcpy(req.ts, ts.data(), 14);

    auto pkt = EncodePkt(kFuncHeartbeat, &req, sizeof(req), st.NextTrans());

    DecodedPacket resp;
    if (!SendAndRecv(st, pkt, resp)) return MakeFail(step, "io send/recv failed", NowMs() - t0);
    PrintPkt(resp);

    if (!ErrOk(resp)) return MakeFail(step, "err_code=" + ErrCodeStr(resp), NowMs() - t0);
    if (resp.body.size() < sizeof(HeartbeatResp)) return MakeFail(step, "body too small for HeartbeatResp", NowMs() - t0);

    HeartbeatResp hr{};
    std::memcpy(&hr, resp.body.data(), sizeof(hr));
    uint32_t ok = ntohl((uint32_t)hr.ok);
    if (ok != 1) return MakeFail(step, "HeartbeatResp.ok!=1", NowMs() - t0);

    return MakePass(step, NowMs() - t0);
}

// 1003：发送短信验证码（注册场景默认 scene="1002"）
static StepResult StepSendSmsCode(ClientState& st) {
    const std::string step = "1003 SendSmsCode";
    int t0 = NowMs();

    // 如果没设置 st.mobile，就让用户输入
    if (st.mobile.empty()) {
        std::cout << "请输入手机号(11位，例如 136xxxxxxxx): ";
        std::string mobile;
        std::getline(std::cin, mobile);
        mobile.erase(std::remove_if(mobile.begin(), mobile.end(),
            [](unsigned char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }),
            mobile.end());
        if (mobile.empty()) return MakeFail(step, "empty mobile", NowMs() - t0);
        st.mobile = mobile;
    }

    SendSmsCodeReq req{};
    FillFixed(req.mobile, sizeof(req.mobile), st.mobile.c_str());

    auto pkt = EncodePkt(kFuncSendSmsCode, &req, sizeof(req), st.NextTrans());

    DecodedPacket resp;
    if (!SendAndRecv(st, pkt, resp)) return MakeFail(step, "io send/recv failed", NowMs() - t0);
    PrintPkt(resp);

    if (!ErrOk(resp)) return MakeFail(step, "err_code=" + ErrCodeStr(resp), NowMs() - t0);
    if (resp.body.size() < sizeof(SendSmsCodeResp)) return MakeFail(step, "body too small for SendSmsCodeResp", NowMs() - t0);

    SendSmsCodeResp sr{};
    std::memcpy(&sr, resp.body.data(), sizeof(sr));
    uint32_t result = ntohl((uint32_t)sr.result);
    uint32_t expire_sec = ntohl((uint32_t)sr.expire_sec);
    uint32_t retry_after = ntohl((uint32_t)sr.retry_after_sec);

    std::cout << "  send_sms result=" << result
        << " expire_sec=" << expire_sec
        << " retry_after_sec=" << retry_after
        << " flowid=" << FixedStr(sr.update_flowid, sizeof(sr.update_flowid))
        << "\n";

    st.last_sms_code6.clear();
    bool has_dbg = false;
    for (int i = 0; i < 6; ++i) {
        if (sr.debug_code[i] != 0) { has_dbg = true; break; }
    }
    if (has_dbg) {
        st.last_sms_code6.assign(sr.debug_code, sr.debug_code + 6);
        std::cout << "  [DEBUG] server debug_code=" << st.last_sms_code6 << " (MOCK mode)\n";
    }
    else {
        std::cout << "  [INFO] no debug_code (likely real SMS mode)\n";
    }

    if (result != 1) {
        std::ostringstream oss;
        oss << "result=" << result << " retry_after=" << retry_after;
        return MakeFail(step, oss.str(), NowMs() - t0);
    }
    if (retry_after > 0) {
        std::ostringstream oss;
        oss << "too fast, retry_after=" << retry_after;
        return MakeFail(step, oss.str(), NowMs() - t0);
    }

    return MakePass(step, NowMs() - t0);
}

// 1002：注册（会先确保有验证码：优先用 debug_code；没有则提示输入）
static StepResult StepRegister(ClientState& st) {
    const std::string step = "1002 Register (with 1003 SMS)";
    int t0 = NowMs();

    // 1) 让你输入手机号
    std::string mobile;
    std::cout << "请输入手机号(11位，例如 136xxxxxxxx): ";
    std::getline(std::cin, mobile);
    mobile.erase(std::remove_if(mobile.begin(), mobile.end(),
        [](unsigned char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }),
        mobile.end());
    if (mobile.empty()) return MakeFail(step, "empty mobile", NowMs() - t0);

    // 2) 先请求 1003 发送验证码
    SendSmsCodeReq sreq{};
    FillFixed(sreq.mobile, sizeof(sreq.mobile), mobile.c_str());
    auto spkt = EncodePkt(kFuncSendSmsCode, &sreq, sizeof(sreq), st.NextTrans());

    DecodedPacket sresp;
    if (!SendAndRecv(st, spkt, sresp)) return MakeFail(step, "io send/recv failed on 1003", NowMs() - t0);
    PrintPkt(sresp);

    // 3) 1003 返回非 0000：可能是 0403 too fast，解析 retry_after_sec 给你看
    uint32_t retry_after = 0;
    std::string debug_code;
    if (sresp.body.size() >= sizeof(SendSmsCodeResp)) {
        SendSmsCodeResp sr{};
        std::memcpy(&sr, sresp.body.data(), sizeof(sr));
        retry_after = ntohl((uint32_t)sr.retry_after_sec);
        debug_code = std::string(sr.debug_code, sr.debug_code + 6);
        debug_code.erase(std::remove(debug_code.begin(), debug_code.end(), '\0'), debug_code.end());
    }
    if (!ErrOk(sresp)) {
        std::ostringstream oss;
        oss << "1003 failed err_code=" << ErrCodeStr(sresp)
            << " retry_after_sec=" << retry_after;
        return MakeFail(step, oss.str(), NowMs() - t0);
    }

    // 4) 拿验证码：Mock 模式用 debug_code；真实短信则让你输入
    int code = 0;
    auto all_digits = [](const std::string& x) {
        if (x.size() != 6) return false;
        for (char c : x) if (c < '0' || c > '9') return false;
        return true;
    };

    if (all_digits(debug_code)) {
        code = std::atoi(debug_code.c_str());
        std::cout << "[INFO] server debug_code=" << debug_code << " (MOCK_SMS=1 常见)\n";
    }
    else {
        std::string in;
        std::cout << "请输入手机收到的 6 位验证码: ";
        std::getline(std::cin, in);
        in.erase(std::remove_if(in.begin(), in.end(),
            [](unsigned char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }),
            in.end());
        if (!all_digits(in)) return MakeFail(step, "bad verify code (need 6 digits)", NowMs() - t0);
        code = std::atoi(in.c_str());
    }

    // 5) 发 1002 注册（username 默认=mobile，所以只发 mobile + pwd_md5 + code）
    RegisterReq req{};
    FillFixed(req.mobile, sizeof(req.mobile), mobile.c_str());
    std::memset(req.pwd_md5, 0, sizeof(req.pwd_md5));
    std::memcpy(req.pwd_md5, st.pwd_md5.data(), std::min<size_t>(32, st.pwd_md5.size()));
    req.Verifycode = htonl((uint32_t)code);

    auto pkt = EncodePkt(kFuncRegister, &req, sizeof(req), st.NextTrans());

    DecodedPacket resp;
    if (!SendAndRecv(st, pkt, resp)) return MakeFail(step, "io send/recv failed on 1002", NowMs() - t0);
    PrintPkt(resp);

    if (!ErrOk(resp)) return MakeFail(step, "err_code=" + ErrCodeStr(resp), NowMs() - t0);
    if (resp.body.size() < sizeof(RegisterResp)) return MakeFail(step, "body too small for RegisterResp", NowMs() - t0);

    RegisterResp rr{};
    std::memcpy(&rr, resp.body.data(), sizeof(rr));
    uint32_t ok = ntohl((uint32_t)rr.reg_ret);
    if (ok != 1) {
        std::ostringstream oss;
        oss << "reg_ret=" << ok << " mobile=" << mobile;
        return MakeFail(step, oss.str(), NowMs() - t0);
    }

    // 6) 让后续 login 用手机号当 username
    st.username = mobile;
    std::cout << "[INFO] 注册成功：后续登录请用 username=手机号\n";
    return MakePass(step, NowMs() - t0);
}

static StepResult StepUploadVideoMeta(ClientState& st) {
    const std::string step = "2021 UploadVideoMeta";
    int t0 = NowMs();

    UploadVideoMetaReq req{};
    req.user_id = htonl(st.user_id);

    std::ostringstream name;
    name << "demo-video-" << st.trans_id;
    FillFixed(req.video_name, sizeof(req.video_name), name.str().c_str());

    std::ostringstream vpath, cpath;
    vpath << "/data/videos/demo_" << st.trans_id << ".mp4";
    cpath << "/data/covers/demo_" << st.trans_id << ".jpg";
    FillFixed(req.video_path, sizeof(req.video_path), vpath.str().c_str());
    FillFixed(req.cover_path, sizeof(req.cover_path), cpath.str().c_str());
    FillFixed(req.cover_fmt, sizeof(req.cover_fmt), "JPG");

    auto pkt = EncodePkt(kFuncUploadVideoMeta, &req, sizeof(req), st.NextTrans());

    DecodedPacket resp;
    if (!SendAndRecv(st, pkt, resp)) return MakeFail(step, "io send/recv failed", NowMs() - t0);
    PrintPkt(resp);

    if (!ErrOk(resp)) return MakeFail(step, "err_code=" + ErrCodeStr(resp), NowMs() - t0);
    if (resp.body.size() < sizeof(UploadVideoMetaResp)) return MakeFail(step, "body too small for UploadVideoMetaResp", NowMs() - t0);

    UploadVideoMetaResp r{};
    std::memcpy(&r, resp.body.data(), sizeof(r));
    uint32_t result = ntohl((uint32_t)r.result);
    uint32_t vid = ntohl((uint32_t)r.video_id);

    std::cout << "  upload_video result=" << result
        << " video_id=" << vid
        << " flowid=" << FixedStr(r.update_flowid, sizeof(r.update_flowid))
        << "\n";

    if (result != 1) return MakeFail(step, "result!=1", NowMs() - t0);
    if (vid == 0) return MakeFail(step, "video_id==0", NowMs() - t0);

    st.last_video_id = vid;
    return MakePass(step, NowMs() - t0);
}

static StepResult StepGetVideoList(ClientState& st) {
    const std::string step = "2020 GetVideoList";
    int t0 = NowMs();

    GetVideoListReq req{};
    req.user_id = htonl(st.user_id);
    req.offset = htonl(0);
    req.limit = htonl(10);

    auto pkt = EncodePkt(kFuncGetVideoList, &req, sizeof(req), st.NextTrans());

    DecodedPacket resp;
    if (!SendAndRecv(st, pkt, resp)) return MakeFail(step, "io send/recv failed", NowMs() - t0);
    PrintPkt(resp);

    if (!ErrOk(resp)) return MakeFail(step, "err_code=" + ErrCodeStr(resp), NowMs() - t0);
    if (resp.body.size() < sizeof(GetVideoListRespHeader)) return MakeFail(step, "body too small for GetVideoListRespHeader", NowMs() - t0);

    GetVideoListRespHeader h{};
    std::memcpy(&h, resp.body.data(), sizeof(h));
    uint32_t result = ntohl((uint32_t)h.result);
    uint32_t count = ntohl((uint32_t)h.count);

    if (result != 1) {
        return MakeFail(step, "result!=1", NowMs() - t0);
    }

    size_t need = sizeof(GetVideoListRespHeader) + (size_t)count * sizeof(VideoItem);
    if (resp.body.size() < need) return MakeFail(step, "body too small for items", NowMs() - t0);

    std::cout << "  [LIST] count=" << count << "\n";
    const uint8_t* p = resp.body.data() + sizeof(GetVideoListRespHeader);

    for (uint32_t i = 0; i < count; ++i) {
        VideoItem it{};
        std::memcpy(&it, p + (size_t)i * sizeof(VideoItem), sizeof(VideoItem));

        uint32_t vid = ntohl((uint32_t)it.video_id);
        std::string vname = FixedStr(it.video_name, sizeof(it.video_name));
        std::string vpath = FixedStr(it.video_path, sizeof(it.video_path));
        std::string cpath = FixedStr(it.cover_path, sizeof(it.cover_path));
        std::string cfmt = FixedStr(it.cover_fmt, sizeof(it.cover_fmt));

        std::cout << "    [" << i << "] video_id=" << vid
            << " name=" << vname
            << " video_path=" << vpath
            << " cover_path=" << cpath
            << " cover_fmt=" << cfmt
            << "\n";

        if (i == 0 && vid != 0) st.last_video_id = vid; // 顺便更新一个可用 video_id
    }

    return MakePass(step, NowMs() - t0);
}

static StepResult StepUploadPlayInfo(ClientState& st) {
    const std::string step = "2010 UploadPlayInfo";
    int t0 = NowMs();

    if (st.last_video_id == 0) return MakeFail(step, "last_video_id==0 (upload video first)", NowMs() - t0);

    UploadPlayInfoReq req{};
    req.user_id = htonl(st.user_id);
    req.video_id = htonl(st.last_video_id);

    FillFixed(req.video_name, sizeof(req.video_name), "demo-video");
    req.seek_sec = htonl(12);
    req.duration_sec = htonl(120);

    const std::string t19 = NowTime19();
    FillFixed(req.play_time, sizeof(req.play_time), t19.c_str());
    FillFixed(req.location, sizeof(req.location), "Tokyo");

    auto pkt = EncodePkt(kFuncUploadPlayInfo, &req, sizeof(req), st.NextTrans());

    DecodedPacket resp;
    if (!SendAndRecv(st, pkt, resp)) return MakeFail(step, "io send/recv failed", NowMs() - t0);
    PrintPkt(resp);

    if (!ErrOk(resp)) return MakeFail(step, "err_code=" + ErrCodeStr(resp), NowMs() - t0);
    if (resp.body.size() < sizeof(UploadPlayInfoResp)) return MakeFail(step, "body too small for UploadPlayInfoResp", NowMs() - t0);

    UploadPlayInfoResp r{};
    std::memcpy(&r, resp.body.data(), sizeof(r));
    uint32_t ok = ntohl((uint32_t)r.result);

    std::cout << "  upload_play result=" << ok
        << " flowid=" << FixedStr(r.update_flowid, sizeof(r.update_flowid))
        << "\n";

    if (ok != 1) return MakeFail(step, "result!=1", NowMs() - t0);

    return MakePass(step, NowMs() - t0);
}

static StepResult StepGetPlayRecord(ClientState& st) {
    const std::string step = "2002 GetPlayRecord";
    int t0 = NowMs();

    if (st.last_video_id == 0) return MakeFail(step, "last_video_id==0 (upload video first)", NowMs() - t0);

    GetPlayRecordReq req{};
    req.user_id = htonl(st.user_id);
    req.video_id = htonl(st.last_video_id);

    auto pkt = EncodePkt(kFuncGetPlayRecord, &req, sizeof(req), st.NextTrans());

    DecodedPacket resp;
    if (!SendAndRecv(st, pkt, resp)) return MakeFail(step, "io send/recv failed", NowMs() - t0);
    PrintPkt(resp);

    if (!ErrOk(resp)) return MakeFail(step, "err_code=" + ErrCodeStr(resp), NowMs() - t0);
    if (resp.body.size() < sizeof(GetPlayRecordResp)) return MakeFail(step, "body too small for GetPlayRecordResp", NowMs() - t0);

    GetPlayRecordResp r{};
    std::memcpy(&r, resp.body.data(), sizeof(r));

    uint32_t uid = ntohl((uint32_t)r.user_id);
    uint32_t vid = ntohl((uint32_t)r.video_id);
    uint32_t seek = ntohl((uint32_t)r.video_seek);
    uint32_t dur = ntohl((uint32_t)r.video_duration);
    std::string flow = FixedStr(r.update_flowid, sizeof(r.update_flowid));

    std::cout << "  [PLAY] user_id=" << uid
        << " video_id=" << vid
        << " seek_sec=" << seek
        << " duration_sec=" << dur
        << " flowid=" << flow
        << "\n";

    if (uid != st.user_id || vid != st.last_video_id) {
        std::ostringstream oss;
        oss << "uid/vid mismatch resp(" << uid << "," << vid << ") expect(" << st.user_id << "," << st.last_video_id << ")";
        return MakeFail(step, oss.str(), NowMs() - t0);
    }

    return MakePass(step, NowMs() - t0);
}

static StepResult StepDeleteVideo(ClientState& st) {
    const std::string step = "2022 DeleteVideo";
    int t0 = NowMs();

    if (st.last_video_id == 0) return MakeFail(step, "last_video_id==0", NowMs() - t0);

    DeleteVideoReq req{};
    req.user_id = htonl(st.user_id);
    req.video_id = htonl(st.last_video_id);

    auto pkt = EncodePkt(kFuncDeleteVideo, &req, sizeof(req), st.NextTrans());

    DecodedPacket resp;
    if (!SendAndRecv(st, pkt, resp)) return MakeFail(step, "io send/recv failed", NowMs() - t0);
    PrintPkt(resp);

    if (!ErrOk(resp)) return MakeFail(step, "err_code=" + ErrCodeStr(resp), NowMs() - t0);
    if (resp.body.size() < sizeof(DeleteVideoResp)) return MakeFail(step, "body too small for DeleteVideoResp", NowMs() - t0);

    DeleteVideoResp r{};
    std::memcpy(&r, resp.body.data(), sizeof(r));
    uint32_t ok = ntohl((uint32_t)r.result);

    std::cout << "  delete_video result=" << ok
        << " flowid=" << FixedStr(r.update_flowid, sizeof(r.update_flowid))
        << "\n";

    if (ok != 1) return MakeFail(step, "result!=1", NowMs() - t0);

    return MakePass(step, NowMs() - t0);
}

static StepResult StepUploadFeature2001(ClientState& st) {
    const std::string step = "2001 UploadFeatureImage (FRAG)";
    int t0 = NowMs();

    if (st.user_id == 0) return MakeFail(step, "user_id==0 (login first)", NowMs() - t0);
    if (st.last_video_id == 0) return MakeFail(step, "last_video_id==0 (upload video first)", NowMs() - t0);

    std::cout << "请输入图片文件路径(例如 /tmp/a.jpg): ";
    std::string path;
    std::getline(std::cin, path);
    path = TrimInput(path);
    if (path.empty()) return MakeFail(step, "empty image path", NowMs() - t0);

    std::cout << "请输入图片格式(JPG/PNG，回车自动根据后缀): ";
    std::string fmt_in;
    std::getline(std::cin, fmt_in);

    std::vector<uint8_t> img;
    if (!ReadFileAll(path, img)) return MakeFail(step, "read file failed", NowMs() - t0);

    const std::string fmt = GuessImgFmt(path, fmt_in);
    const std::string now23 = NowTime23();

    // 每片 body 大小（稳妥 <= 3500）
    const size_t kChunk = 3500;

    UploadFeatureReqFixed fixed{};
    fixed.user_id = htonl(st.user_id);
    fixed.video_id = htonl(st.last_video_id);
    FillFixed(fixed.now_time, sizeof(fixed.now_time), now23.c_str());
    FillFixed(fixed.img_fmt, sizeof(fixed.img_fmt), fmt.c_str());
    fixed.img_len = htonl((uint32_t)img.size());

    const size_t fixed_sz = sizeof(UploadFeatureReqFixed);
    if (kChunk <= fixed_sz) return MakeFail(step, "chunk too small", NowMs() - t0);

    const size_t first_cap = kChunk - fixed_sz;
    const size_t img_len = img.size();

    size_t sum = 1;
    if (img_len > first_cap) {
        size_t remain = img_len - first_cap;
        sum = 1 + (remain + kChunk - 1) / kChunk;
    }
    if (sum > 255) return MakeFail(step, "too many fragments (>255)", NowMs() - t0);

    uint32_t tid = st.NextTrans();

    std::cout << "  [2001] image_bytes=" << img_len
        << " chunk=" << kChunk
        << " sum=" << sum
        << " trans_id=" << tid
        << "\n";

    if (!EnsureConnected(st)) return MakeFail(step, "connect failed", NowMs() - t0);

    // 1) 第1片：fixed + img_part1
    size_t off = 0;
    {
        size_t take = std::min(first_cap, img_len);
        std::vector<uint8_t> body(fixed_sz + take);
        std::memcpy(body.data(), &fixed, fixed_sz);
        if (take) std::memcpy(body.data() + fixed_sz, img.data(), take);

        auto pkt = EncodePkt(kFuncUploadFeature, body.data(), body.size(), tid, 1, (uint8_t)sum);
        if (!SendAll(st.fd, pkt.data(), pkt.size())) return MakeFail(step, "send frag#1 failed", NowMs() - t0);
        off += take;
    }

    // 2) 第2..N片：纯 img bytes
    uint8_t seq = 2;
    while (off < img_len) {
        size_t take = std::min(kChunk, img_len - off);
        auto pkt = EncodePkt(kFuncUploadFeature, img.data() + off, take, tid, seq, (uint8_t)sum);
        if (!SendAll(st.fd, pkt.data(), pkt.size())) {
            std::ostringstream oss;
            oss << "send frag#" << (int)seq << " failed";
            return MakeFail(step, oss.str(), NowMs() - t0);
        }
        off += take;
        ++seq;
    }

    // 3) 等最终响应
    for (int tries = 0; tries < 16; ++tries) {
        DecodedPacket resp;
        if (!RecvOnePacket(st.fd, st.rxbuf, resp, 10000)) return MakeFail(step, "recv final resp timeout", NowMs() - t0);
        PrintPkt(resp);

        std::string func(resp.func_id, resp.func_id + 4);
        if (func != "2001") continue; // 理论不会出现，容错

        if (!ErrOk(resp)) {
            std::ostringstream oss;
            oss << "err_code=" << ErrCodeStr(resp)
                << " err_msg=" << SafeStr(resp.err_msg, kErrMsgLen);
            return MakeFail(step, oss.str(), NowMs() - t0);
        }

        if (resp.body.size() < sizeof(UploadFeatureResp))
            return MakeFail(step, "body too small for UploadFeatureResp", NowMs() - t0);

        UploadFeatureResp ur{};
        std::memcpy(&ur, resp.body.data(), sizeof(ur));
        uint32_t ok = ntohl((uint32_t)ur.result);
        std::string flowid = FixedStr(ur.update_flowid, sizeof(ur.update_flowid));

        std::cout << "  upload_feature result=" << ok << " flowid=" << flowid << "\n";

        if (ok != 1) return MakeFail(step, "result!=1", NowMs() - t0);
        if (flowid.empty()) return MakeFail(step, "empty flowid", NowMs() - t0);

        st.last_feature_flowid = flowid;
        return MakePass(step, NowMs() - t0);
    }

    return MakeFail(step, "no valid final resp", NowMs() - t0);
}

// =========================
// 2004：按 flowid 获取图片并保存到本地
// - Resp 可能分片：第1片 body=GetFeatureImageRespFixed+首段；后续片 body=纯 bytes
// =========================
static StepResult StepGetFeatureImage2004(ClientState& st) {
    const std::string step = "2004 GetFeatureImage (SAVE_LOCAL)";
    int t0 = NowMs();

    std::string flowid = st.last_feature_flowid;
    if (flowid.empty()) {
        std::cout << "请输入 update_flowid(23位): ";
        std::getline(std::cin, flowid);
        flowid.erase(std::remove_if(flowid.begin(), flowid.end(),
            [](unsigned char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }), flowid.end());
    }
    if (flowid.empty()) return MakeFail(step, "empty flowid", NowMs() - t0);

    GetFeatureImageReq req{};
    FillFixed(req.update_flowid, sizeof(req.update_flowid), flowid.c_str());

    const uint32_t tid = st.NextTrans();
    auto pkt = EncodePkt(kFuncGetFeatureImage, &req, sizeof(req), tid);

    if (!EnsureConnected(st)) return MakeFail(step, "connect failed", NowMs() - t0);
    if (!SendAll(st.fd, pkt.data(), pkt.size())) return MakeFail(step, "send failed", NowMs() - t0);

    // 1) 收第1片
    DecodedPacket r0;
    if (!RecvOnePacket(st.fd, st.rxbuf, r0, 10000)) return MakeFail(step, "recv timeout", NowMs() - t0);
    PrintPkt(r0);

    if (std::string(r0.func_id, r0.func_id + 4) != "2004")
        return MakeFail(step, "unexpected func_id", NowMs() - t0);

    if (!ErrOk(r0)) {
        std::ostringstream oss;
        oss << "err_code=" << ErrCodeStr(r0) << " err_msg=" << SafeStr(r0.err_msg, kErrMsgLen);
        return MakeFail(step, oss.str(), NowMs() - t0);
    }

    if (r0.body.size() < sizeof(GetFeatureImageRespFixed))
        return MakeFail(step, "body too small", NowMs() - t0);

    GetFeatureImageRespFixed f{};
    std::memcpy(&f, r0.body.data(), sizeof(f));
    const uint32_t ok = ntohl((uint32_t)f.result);
    const uint32_t img_len = ntohl((uint32_t)f.img_len);

    if (ok != 1 || img_len == 0) {
        std::ostringstream oss;
        oss << "result=" << ok << " img_len=" << img_len;
        return MakeFail(step, oss.str(), NowMs() - t0);
    }
    if (img_len > 8 * 1024 * 1024) return MakeFail(step, "img_len too large", NowMs() - t0);

    std::vector<uint8_t> img;
    img.resize(img_len);
    size_t got = 0;

    // 首段 bytes
    const size_t first_bytes = r0.body.size() - sizeof(GetFeatureImageRespFixed);
    if (first_bytes) {
        size_t take = std::min(first_bytes, (size_t)img_len);
        std::memcpy(img.data(), r0.body.data() + sizeof(GetFeatureImageRespFixed), take);
        got += take;
    }

    const uint8_t sum = r0.packet_sum;

    // 2) 收后续片
    for (uint8_t expect_seq = 2; expect_seq <= sum; ++expect_seq) {
        DecodedPacket ri;
        if (!RecvOnePacket(st.fd,st.rxbuf, ri, 10000)) return MakeFail(step, "recv frag timeout", NowMs() - t0);
        PrintPkt(ri);

        if (std::string(ri.func_id, ri.func_id + 4) != "2004")
            return MakeFail(step, "unexpected func in frag", NowMs() - t0);
        if (ri.trans_id != tid) {
            // 容错：忽略非本次 trans 的包
            --expect_seq;
            continue;
        }
        if (!ErrOk(ri)) return MakeFail(step, "frag err_code not ok", NowMs() - t0);
        if (ri.packet_seq != expect_seq) return MakeFail(step, "frag seq mismatch", NowMs() - t0);

        const size_t remain = img_len - got;
        const size_t take = std::min(remain, ri.body.size());
        if (take) {
            std::memcpy(img.data() + got, ri.body.data(), take);
            got += take;
        }
    }

    if (got != img_len) {
        std::ostringstream oss;
        oss << "got=" << got << " expect=" << img_len;
        return MakeFail(step, oss.str(), NowMs() - t0);
    }

    const std::string ext = GuessExtByMagic(img);
    std::string out = "out_2004_" + flowid + ext;
    if (!WriteFileAll(out, img)) return MakeFail(step, "write file failed", NowMs() - t0);

    std::cout << "  [SAVED] " << out << " bytes=" << img_len << "\n";
    st.last_feature_flowid = flowid;
    return MakePass(step, NowMs() - t0);
}

static StepResult StepDedup2021(ClientState& st) {
    const std::string step = "DEDUP 2021 same trans_id";
    int t0 = NowMs();
    const uint32_t fixed_tid = 9999;

    UploadVideoMetaReq req{};
    req.user_id = htonl(st.user_id);
    FillFixed(req.video_name, sizeof(req.video_name), "dedup-video");
    FillFixed(req.video_path, sizeof(req.video_path), "/data/videos/dedup.mp4");
    FillFixed(req.cover_path, sizeof(req.cover_path), "/data/covers/dedup.jpg");
    FillFixed(req.cover_fmt, sizeof(req.cover_fmt), "JPG");

    auto pkt1 = EncodePkt(kFuncUploadVideoMeta, &req, sizeof(req), fixed_tid);
    auto pkt2 = EncodePkt(kFuncUploadVideoMeta, &req, sizeof(req), fixed_tid);

    DecodedPacket r1, r2;
    if (!SendAndRecv(st, pkt1, r1)) return MakeFail(step, "io failed on #1", NowMs() - t0);
    PrintPkt(r1);
    if (!SendAndRecv(st, pkt2, r2)) return MakeFail(step, "io failed on #2", NowMs() - t0);
    PrintPkt(r2);

    if (!ErrOk(r1) || !ErrOk(r2)) return MakeFail(step, "err_code not ok", NowMs() - t0);

    bool same_err = (std::memcmp(r1.err_code, r2.err_code, 4) == 0);
    bool same_body = (r1.body == r2.body);
    bool same_msg = (std::string(r1.err_msg, r1.err_msg + kErrMsgLen) ==
        std::string(r2.err_msg, r2.err_msg + kErrMsgLen));
    if (!same_err || !same_body || !same_msg) {
        std::ostringstream oss;
        oss << "same_err=" << same_err << " same_msg=" << same_msg << " same_body=" << same_body;
        return MakeFail(step, oss.str(), NowMs() - t0);
    }

    return MakePass(step, NowMs() - t0);
}


static StepResult StepGetFeatureImageList2003(ClientState& st) {
    const std::string step = "2003 GetFeatureImageList (NEW)";
    int t0 = NowMs();

    if (st.user_id == 0) return MakeFail(step, "user_id==0 (login first)", NowMs() - t0);

    int offset = 0;
    int limit = 10;

    std::cout << "请输入 offset(默认0): ";
    std::string s1; std::getline(std::cin, s1);
    s1 = TrimInput(s1);
    if (!s1.empty()) offset = std::atoi(s1.c_str());

    std::cout << "请输入 limit(默认10，建议<=95): ";
    std::string s2; std::getline(std::cin, s2);
    s2 = TrimInput(s2);
    if (!s2.empty()) limit = std::atoi(s2.c_str());

    if (offset < 0) offset = 0;
    if (limit <= 0) limit = 10;

    GetFeatureImageListReq req{};
    req.user_id = htonl(st.user_id);
    req.offset = htonl((uint32_t)offset);
    req.limit = htonl((uint32_t)limit);

    auto pkt = EncodePkt(kFuncGetFeatureImageList, &req, sizeof(req), st.NextTrans());

    DecodedPacket resp;
    if (!SendAndRecv(st, pkt, resp)) return MakeFail(step, "io send/recv failed", NowMs() - t0);
    PrintPkt(resp);

    if (!ErrOk(resp)) return MakeFail(step, "err_code=" + ErrCodeStr(resp), NowMs() - t0);
    if (resp.body.size() < sizeof(GetFeatureImageListRespHeader))
        return MakeFail(step, "body too small for header", NowMs() - t0);

    GetFeatureImageListRespHeader h{};
    std::memcpy(&h, resp.body.data(), sizeof(h));
    uint32_t result = ntohl((uint32_t)h.result);
    uint32_t total = ntohl((uint32_t)h.total);
    uint32_t count = ntohl((uint32_t)h.count);

    if (result != 1) return MakeFail(step, "result!=1", NowMs() - t0);

    size_t need = sizeof(GetFeatureImageListRespHeader) + (size_t)count * sizeof(FeatureImageItem);
    if (resp.body.size() < need) return MakeFail(step, "body too small for items", NowMs() - t0);

    std::cout << "  [FEATURE_LIST] total=" << total << " count=" << count << "\n";

    const uint8_t* p = resp.body.data() + sizeof(GetFeatureImageListRespHeader);
    for (uint32_t i = 0; i < count; ++i) {
        FeatureImageItem it{};
        std::memcpy(&it, p + (size_t)i * sizeof(FeatureImageItem), sizeof(FeatureImageItem));

        std::string created_at = FixedStr(it.created_at, sizeof(it.created_at));
        std::string flowid = FixedStr(it.update_flowid, sizeof(it.update_flowid));

        std::cout << "    [" << i << "] created_at=" << created_at
            << " flowid=" << flowid << "\n";

        if (i == 0 && !flowid.empty()) st.last_feature_flowid = flowid;
    }

    return MakePass(step, NowMs() - t0);
}

// ------------------ Core Flow ------------------
static void RunCoreFlow(ClientState& st, bool strict_mode) {
    std::cout << "\n=== RUN CORE FLOW strict=" << (strict_mode ? "YES" : "NO") << " ===\n";
    PrintState(st);

    std::vector<StepResult> results;

    auto RunStep = [&](StepResult r) -> bool {
        results.push_back(r);
        PrintStep(r);
        if (strict_mode && !r.pass) {
            PrintSummary(results);
            std::cout << "STOP: strict mode\n";
            return false;
        }
        return true;
    };

    // 你现有 core flow 是基于已存在账号（先登录）
    if (!RunStep(StepLogin(st))) return;
    if (!RunStep(StepHeartbeat(st))) return;
    if (!RunStep(StepUploadVideoMeta(st))) return;
    if (!RunStep(StepGetVideoList(st))) return;
    if (!RunStep(StepUploadPlayInfo(st))) return;
    if (!RunStep(StepGetPlayRecord(st))) return;
    if (!RunStep(StepDeleteVideo(st))) return;

    PrintSummary(results);
}

// 一键：注册->登录->跑视频流程（适合全新环境）
static void RunRegisterAndFlow(ClientState& st, bool strict_mode) {
    std::cout << "\n=== RUN REGISTER+FLOW strict=" << (strict_mode ? "YES" : "NO") << " ===\n";
    PrintState(st);

    std::vector<StepResult> results;
    auto RunStep = [&](StepResult r) -> bool {
        results.push_back(r);
        PrintStep(r);
        if (strict_mode && !r.pass) {
            PrintSummary(results);
            std::cout << "STOP: strict mode\n";
            return false;
        }
        return true;
    };

    if (!RunStep(StepRegister(st))) return;
    if (!RunStep(StepLogin(st))) return;
    if (!RunStep(StepUploadVideoMeta(st))) return;
    if (!RunStep(StepGetVideoList(st))) return;
    if (!RunStep(StepUploadPlayInfo(st))) return;
    if (!RunStep(StepGetPlayRecord(st))) return;
    if (!RunStep(StepDeleteVideo(st))) return;

    PrintSummary(results);
}

// ------------------ Menu ------------------
static void PrintMenu() {
    std::cout <<
        "\n========== Protocol Client (AUTO + ASSERT) ==========\n"
        " 1) 单测：1001 登录\n"
        " 2) 单测：0001 心跳\n"
        " 3) 单测：1003 发送短信验证码\n"
        " 4) 单测：1002 注册（内部会先1003发码；mock自动拿debug_code；真实短信需输入验证码）\n"
        " 5) 单测：2021 上报视频元信息\n"
        " 6) 单测：2020 获取视频列表（成功打印列表）\n"
        " 7) 单测：2010 上传播放记录\n"
        " 8) 单测：2002 获取播放记录（成功打印记录）\n"
        " 9) 单测：2022 删除视频\n"
        "10) 单测：幂等验证（2021 同 trans_id 连发两次）\n"
        "11) 单测：2001 上传特征图片（分片上传）\n"
        "12) 单测：2003 获取特征图片列表（新版：仅created_at+flowid）\n"
        "13) 单测：2004 获取特征图片并保存到本地\n"
        "96) 一键：注册->登录->视频流程（宽松模式）\n"
        "97) 一键跑通（宽松模式：失败也继续）\n"
        "98) 一键跑通（严格模式：失败即停止）\n"
        "99) 退出\n"
        "====================================================\n"
        "请输入数字: ";
}

static void AutoParseArgs(ClientState& st, int argc, char** argv) {
    // 兼容两种用法：
    //  1) ./client 9000 127.0.0.1   （你原来的顺序）
    //  2) ./client 127.0.0.1 9000   （更常见的顺序）
    if (argc >= 2) {
        std::string a1 = argv[1];
        bool is_ip = (a1.find('.') != std::string::npos);
        if (is_ip) {
            st.ip = a1;
            if (argc >= 3) st.port = std::atoi(argv[2]);
        }
        else {
            st.port = std::atoi(argv[1]);
            if (argc >= 3) st.ip = argv[2];
        }
    }
}

int main(int argc, char** argv) {
    ClientState st;
    AutoParseArgs(st, argc, argv);

    st.fd = ConnectTo(st.ip, st.port);
    if (st.fd < 0) {
        std::cerr << "connect failed: " << st.ip << ":" << st.port << "\n";
        return 1;
    }
    std::cout << "[OK] connected: " << st.ip << ":" << st.port << "\n";
    PrintState(st);

    while (true) {
        PrintMenu();
        std::string s;
        std::getline(std::cin, s);
        if (s.empty()) continue;

        int c = std::atoi(s.c_str());
        if (c == 99) break;

        StepResult r;
        switch (c) {
        case 1: r = StepLogin(st); PrintStep(r); break;
        case 2: r = StepHeartbeat(st); PrintStep(r); break;
        case 3: r = StepSendSmsCode(st); PrintStep(r); break;
        case 4: r = StepRegister(st); PrintStep(r); break;
        case 5: r = StepUploadVideoMeta(st); PrintStep(r); break;
        case 6: r = StepGetVideoList(st); PrintStep(r); break;
        case 7: r = StepUploadPlayInfo(st); PrintStep(r); break;
        case 8: r = StepGetPlayRecord(st); PrintStep(r); break;
        case 9: r = StepDeleteVideo(st); PrintStep(r); break;
        case 10: r = StepDedup2021(st); PrintStep(r); break;
        case 11: r = StepUploadFeature2001(st); PrintStep(r); break;
        case 12: r = StepGetFeatureImageList2003(st); PrintStep(r); break;
        case 13: r = StepGetFeatureImage2004(st); PrintStep(r); break;
        case 96: RunRegisterAndFlow(st, false); break;
        case 97: RunCoreFlow(st, false); break;
        case 98: RunCoreFlow(st, true); break;
        default:
            std::cout << "unknown choice\n";
            break;
        }
    }

    if (st.fd >= 0) ::close(st.fd);
    return 0;
}
