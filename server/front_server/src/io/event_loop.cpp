#include "io/event_loop.h"
#include "ipc/ipc_envelope.h"
#include "net/tcp_connection.h"
#include "protocol/protocol_bodies.h"
#include <arpa/inet.h>

#include <errno.h>
#include <sys/epoll.h>
#include <sys/socket.h>

#include <cstring>
#include <string>
#include <iostream>


static uint64_t NowMsMonotonic() {
    timespec ts{};
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000ull + (uint64_t)ts.tv_nsec / 1000000ull;
}


EventLoop::EventLoop(uint16_t port,
    ConnectionManager* mgr,
    ThreadPool* pool,
    IpcClient* ipc,
    FrontRtMonitor* rt,
    int login_timeout_ms,
    int heartbeat_timeout_ms,
    int tick_ms)
    : listener_(),
    poller_(),
    mgr_(mgr),
    pool_(pool),
    ipc_(ipc),
    rt_(rt),
    wakeup_(),
    timer_(),             
    pending_writes_(),
    port_(port),
    login_timeout_ms_(login_timeout_ms <= 0 ? 120000 : login_timeout_ms),
    tick_ms_(tick_ms <= 0 ? 1000 : tick_ms) { 

    // 启动监听
    if (!listener_.Start(port_, 128)) {
        std::cerr << "[FRONT] listener start failed\n";
    }

    // 注册 listener fd
    // 注册 listener fd
    poller_.Add(listener_.fd(), EPOLLIN);

    // 注册 wakeup fd
    poller_.Add(wakeup_.fd(), EPOLLIN);

    // [ADD] 注册 timerfd：周期扫描踢未登录连接
    timer_.StartPeriodic(tick_ms_);
    poller_.Add(timer_.fd(), EPOLLIN);

    std::cout << "[FRONT] listen on port " << port_
        << " login_timeout_ms=" << login_timeout_ms_
        << " heartbeat_timeout_ms=" << heartbeat_timeout_ms_
        << " tick_ms=" << tick_ms_ << "\n";

}

void EventLoop::NotifyWrite(int fd) {
    // 响应线程：只负责入队并唤醒
    pending_writes_.Push(fd);
    wakeup_.Write(1);
}

void EventLoop::Run() {
    std::vector<epoll_event> events;

    while (true) {
        int n = poller_.Wait(events, -1);
        if (n < 0) {
            if (errno == EINTR) continue;
            break;
        }

        for (const auto& ev : events) {
            int fd = ev.data.fd;

            if (fd == listener_.fd()) {
                HandleAccept();
                continue;
            }

            if (fd == wakeup_.fd()) {
                HandleWakeup();
                continue;
            }

            if (ev.events & (EPOLLERR | EPOLLHUP | EPOLLRDHUP)) {
                CloseConn(fd);
                continue;
            }

            if (fd == timer_.fd()) {
                HandleTimer();
                continue;
            }


            if (ev.events & EPOLLIN) {
                HandleRead(fd);
            }
            if (ev.events & EPOLLOUT) {
                HandleWrite(fd);
            }
        }
    }
}

void EventLoop::HandleAccept() {
    while (true) {
        // [STEP10-2] 接收新连接时获取客户端 IP
        std::string peer_ip;
        Socket cs = listener_.Accept(&peer_ip);   // 传入 out_peer_ip
        if (!cs.valid()) break;                   // 一般是 EAGAIN/EWOULDBLOCK

        cs.SetNonBlocking(true);
        cs.SetTcpNoDelay(true);

        const int cfd = cs.fd();

        // [STEP10-2] 把 peer_ip 传进连接对象（ConnectionManager 内部创建 TcpConnection）
        mgr_->Add(std::move(cs), peer_ip);

        poller_.Add(cfd, EPOLLIN | EPOLLRDHUP);

        // [ADD] 记录新连接
        if (rt_) rt_->OnAccept(cfd, peer_ip);

        std::cout << "[FRONT] accept fd=" << cfd << " ip=" << peer_ip << "\n";
        std::cout << "[DBG] rt_ptr=" << (void*)rt_ << "\n";

    }
}


void EventLoop::HandleWakeup() {
    wakeup_.ReadAll();

    std::vector<int> fds;
    pending_writes_.DrainAll(fds);

    for (int fd : fds) {
        EnableWriteInIoThread(fd);
    }
}

void EventLoop::EnableWriteInIoThread(int fd) {
    auto conn = mgr_->Get(fd);
    if (!conn) return;
    poller_.Mod(fd, EPOLLIN | EPOLLOUT | EPOLLRDHUP);
}

// ===== 未登录拦截：仅允许白名单 func 在未登录状态下访问 =====
static const std::string kAllowLogin = "1001";
static const std::string kAllowHeartbeat = "0001";
static const std::string kAllowRegister = "1002";
static const std::string kAllowSendSms = "1003";


void EventLoop::HandleRead(int fd) {
    uint8_t buf[1024];

    auto conn = mgr_->Get(fd);
    if (!conn) {
        CloseConn(fd);
        return;
    }

    while (true) {
        ssize_t r = ::recv(fd, buf, sizeof(buf), 0);
        if (r < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) break;
            CloseConn(fd);
            break;
        }
        if (r == 0) {
            CloseConn(fd);
            break;
        }

        // 追加到输入缓冲
        conn->AppendIn(buf, static_cast<size_t>(r));
        conn->MarkActive(NowMsMonotonic());

        // 安全阈值：避免一直不成包导致内存膨胀
        static const size_t kMaxInBuf = 1 << 20; // 1MB
        if (conn->InBufSize() > kMaxInBuf) {
            CloseConn(fd);
            break;
        }

        // 循环拆包：每拆出一包，就处理一次
        DecodedPacket pkt;
        while (conn->TryPopDecoded(pkt)) {
            const std::string func(pkt.func_id, pkt.func_id + 4);

            // ===== 未登录拦截：仅允许白名单 func 在未登录状态下访问 =====
            if (!conn->logged_in() &&
                func != kAllowLogin &&
                func != kAllowHeartbeat &&
                func != kAllowRegister &&
                func != kAllowSendSms) {

                std::vector<uint8_t> deny = ProtocolCodec::Encode(
                    pkt.func_id,
                    nullptr, 0,
                    pkt.trans_id,
                    pkt.packet_seq,
                    pkt.packet_sum,
                    ErrorCode::kNotLogin,
                    "not login");

                conn->AppendOut(deny.data(), deny.size());
                EnableWriteInIoThread(fd);
                continue;
            }

            // 只有“拆包成功”才记录（这里才是真实业务包）
            if (rt_) rt_->OnRecvPacket(fd, func, (uint32_t)pkt.body.size(), conn->peer_ip());

            // 观察是否收到了 2001 大分片
            // std::cout << "[DBG] decoded func=" << func
            //           << " seq/sum=" << (int)pkt.packet_seq << "/" << (int)pkt.packet_sum
            //           << " body_len=" << pkt.body.size()
            //           << " fd=" << fd << "\n";

            const std::string ip = conn->peer_ip();
            {
                const size_t kMaxBodyForIpc =
                    kSlotPayloadMax - sizeof(IpcEnvelope) - sizeof(ProtoIpcHeader); // 4096-16-62=4018

                // 只有 2001 允许外层分片 body > 4018
                if (func == "2001" && pkt.body.size() > kMaxBodyForIpc) {
                    // ---- 1) 写入前置缓存 ----
                    GwFragKey key;
                    key.fd = fd;
                    key.conn_uid = conn->conn_uid();
                    key.trans_id = pkt.trans_id;

                    GwFragEntry& e = gw_2001_cache_[key];
                    e.last_touch_ms = NowMsMonotonic();

                    if (e.sum == 0) {
                        e.sum = pkt.packet_sum;
                        e.frags.assign(e.sum, std::vector<uint8_t>());
                    }
                    else if (e.sum != pkt.packet_sum) {
                        // 分片总数变化：重置缓存重新收
                        e.sum = pkt.packet_sum;
                        e.frags.assign(e.sum, std::vector<uint8_t>());
                    }

                    // seq 合法性
                    if (pkt.packet_seq == 0 || pkt.packet_seq > e.sum) {
                        std::vector<uint8_t> deny = ProtocolCodec::Encode(
                            pkt.func_id, nullptr, 0,
                            pkt.trans_id, pkt.packet_seq, pkt.packet_sum,
                            ErrorCode::kBadPacket, "BAD_SEQ_SUM");
                        conn->AppendOut(deny.data(), deny.size());
                        EnableWriteInIoThread(fd);
                        continue;
                    }

                    // 缓存该分片 body（纯字节）
                    e.frags[pkt.packet_seq - 1] = pkt.body;

                    // ---- 2) 判断是否收齐 ----
                    bool all = true;
                    for (uint8_t i = 0; i < e.sum; ++i) {
                        if (e.frags[i].empty()) { all = false; break; }
                    }
                    if (!all) {
                        // 还没收齐：继续收后续分片，不转发 IPC
                        continue;
                    }

                    // ---- 3) 拼接成完整 full_body ----
                    std::vector<uint8_t> full;
                    size_t total = 0;
                    for (auto& f : e.frags) total += f.size();
                    full.reserve(total);
                    for (auto& f : e.frags) full.insert(full.end(), f.begin(), f.end());

                    gw_2001_cache_.erase(key);

                    // ---- 4) 前置快速校验 fixed + img_len（提前发现拼包错误）----
                    if (full.size() < sizeof(UploadFeatureReqFixed)) {
                        std::vector<uint8_t> deny = ProtocolCodec::Encode(
                            pkt.func_id, nullptr, 0,
                            pkt.trans_id, pkt.packet_seq, pkt.packet_sum,
                            ErrorCode::kBadPacket, "BAD_2001_BODY");
                        conn->AppendOut(deny.data(), deny.size());
                        EnableWriteInIoThread(fd);
                        continue;
                    }

                    UploadFeatureReqFixed uf{};
                    std::memcpy(&uf, full.data(), sizeof(uf));
                    const uint32_t img_len = ntohl((uint32_t)uf.img_len);
                    const size_t expect = sizeof(UploadFeatureReqFixed) + (size_t)img_len;

                    if (img_len == 0 || expect != full.size()) {
                        std::vector<uint8_t> deny = ProtocolCodec::Encode(
                            pkt.func_id, nullptr, 0,
                            pkt.trans_id, pkt.packet_seq, pkt.packet_sum,
                            ErrorCode::kBadPacket, "LEN_MISMATCH");
                        conn->AppendOut(deny.data(), deny.size());
                        EnableWriteInIoThread(fd);
                        continue;
                    }

                    // ---- 5) 二次切片进 IPC：每片 <=4018 ----
                    uint32_t inner_sum_u32 = (uint32_t)((full.size() + kMaxBodyForIpc - 1) / kMaxBodyForIpc);
                    if (inner_sum_u32 == 0 || inner_sum_u32 > 255) {
                        std::vector<uint8_t> deny = ProtocolCodec::Encode(
                            pkt.func_id, nullptr, 0,
                            pkt.trans_id, pkt.packet_seq, pkt.packet_sum,
                            ErrorCode::kInternal, "IMG_TOO_LARGE");
                        conn->AppendOut(deny.data(), deny.size());
                        EnableWriteInIoThread(fd);
                        continue;
                    }
                    const uint8_t inner_sum = (uint8_t)inner_sum_u32;

                    const uint64_t uid = conn->conn_uid();
                    const uint32_t trans_id = pkt.trans_id;

                    // 投递线程池：顺序写 IPC，避免阻塞 IO
                    pool_->Submit([this, fd, uid, ip, trans_id, full = std::move(full), inner_sum]() mutable {
                        const size_t kMaxBody =
                            kSlotPayloadMax - sizeof(IpcEnvelope) - sizeof(ProtoIpcHeader);

                        for (uint8_t seq = 1; seq <= inner_sum; ++seq) {
                            const size_t off = (size_t)(seq - 1) * kMaxBody;
                            const size_t take = std::min(kMaxBody, full.size() - off);

                            DecodedPacket ipkt;
                            ipkt.trans_id = trans_id;
                            ipkt.packet_seq = seq;
                            ipkt.packet_sum = inner_sum;
                            std::memcpy(ipkt.func_id, "2001", 4);
                            ipkt.body.assign(full.begin() + off, full.begin() + off + take);

                            std::vector<uint8_t> proto_ipc = BuildProtoIpcPayload(ipkt, ip);

                            IpcEnvelope env{};
                            env.conn_id = fd;
                            env.conn_uid = uid;
                            env.payload_len = (uint32_t)proto_ipc.size();

                            std::vector<uint8_t> out(sizeof(IpcEnvelope) + proto_ipc.size());
                            std::memcpy(out.data(), &env, sizeof(env));
                            std::memcpy(out.data() + sizeof(env), proto_ipc.data(), proto_ipc.size());

                            ipc_->SendReq(out.data(), (uint32_t)out.size());
                        }
                    });

                    // 已处理，不走普通转发
                    continue;
                }

                // =========================
                // 其它业务：仍然严格限制 IPC payload（>4018 直接拒绝）
                // =========================
                if (pkt.body.size() > kMaxBodyForIpc) {
                    std::vector<uint8_t> deny = ProtocolCodec::Encode(
                        pkt.func_id,
                        nullptr, 0,
                        pkt.trans_id,
                        pkt.packet_seq,
                        pkt.packet_sum,
                        ErrorCode::kInternal,
                        "IPC_TOO_LARGE");

                    conn->AppendOut(deny.data(), deny.size());
                    EnableWriteInIoThread(fd);
                    continue;
                }
            }

            // =========================
            // 普通路径：BuildProtoIpcPayload -> 封装 IpcEnvelope -> SendReq
            // =========================
            std::vector<uint8_t> proto_ipc = BuildProtoIpcPayload(pkt, ip);

            // IPC=4096：防止 slot_pool 截断（超限直接前置回错）
            {
                const size_t max_proto = (size_t)kSlotPayloadMax - sizeof(IpcEnvelope);
                if (proto_ipc.size() > max_proto) {
                    std::vector<uint8_t> deny = ProtocolCodec::Encode(
                        pkt.func_id,
                        nullptr, 0,
                        pkt.trans_id, pkt.packet_seq, pkt.packet_sum,
                        ErrorCode::kInternal, "IPC_TOO_LARGE");
                    conn->AppendOut(deny.data(), deny.size());
                    EnableWriteInIoThread(fd);
                    continue;
                }
            }

            const uint64_t uid = conn->conn_uid();
            pool_->Submit([this, fd, uid, proto_ipc]() mutable {
                IpcEnvelope env{};
                env.conn_id = fd;
                env.conn_uid = uid;
                env.payload_len = static_cast<uint32_t>(proto_ipc.size());

                std::vector<uint8_t> out(sizeof(IpcEnvelope) + proto_ipc.size());
                std::memcpy(out.data(), &env, sizeof(IpcEnvelope));
                std::memcpy(out.data() + sizeof(IpcEnvelope), proto_ipc.data(), proto_ipc.size());

                ipc_->SendReq(out.data(), static_cast<uint32_t>(out.size()));
                });
        }
    }
}

void EventLoop::HandleWrite(int fd) {
    auto conn = mgr_->Get(fd);
    if (!conn) {
        CloseConn(fd);
        return;
    }
    size_t sent = 0;                           // [ADD]
    auto res = conn->FlushOut(&sent);          // [MOD]
    //if (sent > 0) std::cout << "[DBG] sent=" << sent << " fd=" << fd << "\n";
    if (sent > 0 && rt_) rt_->OnSendBytes(fd, (uint32_t)sent);  // [ADD]

    if (res == TcpConnection::FlushResult::kFatal) {
        CloseConn(fd);
        return;
    }
    if (res == TcpConnection::FlushResult::kDone) {
        // 发完：关闭 EPOLLOUT
        poller_.Mod(fd, EPOLLIN | EPOLLRDHUP);
    }
    // kAgain：保持 EPOLLOUT，等待下一次可写
}

void EventLoop::HandleTimer() {
    timer_.ReadAll();
    const uint64_t now = NowMsMonotonic();

    std::vector<int> fds = mgr_->SnapshotFds();
    for (int fd : fds) {
        auto conn = mgr_->Get(fd);
        if (!conn) continue;

        if (!conn->logged_in()) {
            //2分钟未登录踢掉
            const uint64_t age = now - conn->accept_ms();
            if ((int)age >= login_timeout_ms_) {
                std::cout << "[FRONT] kick fd=" << fd
                    << " ip=" << conn->peer_ip()
                    << " reason=login_timeout age_ms=" << (unsigned)age
                    << "\n";
                CloseConn(fd);
            }
        }
        else {
            //  已登录：心跳/活跃超时踢掉
            const uint64_t idle = now - conn->last_active_ms();
            if ((int)idle >= heartbeat_timeout_ms_) {
                std::cout << "[FRONT] kick fd=" << fd
                    << " ip=" << conn->peer_ip()
                    << " reason=heartbeat_timeout idle_ms=" << (unsigned)idle
                    << "\n";
                CloseConn(fd);
            }
        }
    }

    {
        const uint64_t kExpireMs = 30000; // 30s
        size_t erased = 0;

        for (auto it = gw_2001_cache_.begin(); it != gw_2001_cache_.end(); ) {
            const uint64_t idle = now - it->second.last_touch_ms;
            if (idle > kExpireMs) {
                 std::cout << "[FRONT][2001] frag cache expired"
                           << " fd=" << it->first.fd
                           << " trans_id=" << it->first.trans_id
                           << " idle_ms=" << (unsigned)idle
                           << " sum=" << (int)it->second.sum
                           << "\n";

                it = gw_2001_cache_.erase(it);
                ++erased;
            }
            else {
                ++it;
            }
        }
    }
}


void EventLoop::CloseConn(int fd) {
    poller_.Del(fd);

    //真正关闭 socket（否则只是从 map 删除，不会释放 fd）
    auto conn = mgr_->Get(fd);
    if (conn) conn->Close();

    mgr_->Remove(fd);
    if (rt_) rt_->OnClose(fd);
    std::cout << "[FRONT] close fd=" << fd << "\n";
}
