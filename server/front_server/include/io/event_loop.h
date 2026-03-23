#pragma once
#include <atomic>
#include <cstdint>
#include <vector>

#include "core/connection_manager.h"
#include "core/fd_queue.h"
#include "core/wakeup_fd.h"
#include "core/timer_fd.h" 
#include "infra/front_rt_monitor.h"
#include "io/epoll_poller.h"
#include "ipc/ipc_client.h"
#include "net/tcp_listener.h"
#include "thread/thread_pool.h"
#include <map>  

/*
 * EventLoop：前置 IO 主循环（对外仅暴露 Run/NotifyWrite）
 *
 * 职责：
 * - 管理 listener / client connections / wakeup_fd 的 epoll 事件
 * - EPOLLIN：读取客户端数据 -> 拆包 -> 投递线程池 -> IPC SendReq
 * - EPOLLOUT：flush connection out_buf
 * - wakeup_fd 可读：处理 pending_writes，统一 Mod 开启 EPOLLOUT
 * - timerfd 可读：周期扫描连接，踢掉超时未登录连接（Step12）
 *
 * 约束：
 * - epoll_ctl 只能在 IO 线程内部执行
 */

 // 前置缓存：兼容大分片客户端（key=conn+trans_id）
struct GwFragKey {
    int fd = 0;
    uint64_t conn_uid = 0;
    uint32_t trans_id = 0;
    bool operator<(const GwFragKey& o) const {
        if (fd != o.fd) return fd < o.fd;
        if (conn_uid != o.conn_uid) return conn_uid < o.conn_uid;
        return trans_id < o.trans_id;
    }
};

struct GwFragEntry {
    uint8_t sum = 0;
    uint64_t last_touch_ms = 0;
    std::vector<std::vector<uint8_t>> frags; // [sum]
};


class EventLoop {
public:
    //login_timeout_ms / tick_ms（同时保留 rt）
    EventLoop(uint16_t port,
        ConnectionManager* mgr,
        ThreadPool* pool,
        IpcClient* ipc,
        FrontRtMonitor* rt,
        int login_timeout_ms,
        int heartbeat_timeout_ms,
        int tick_ms);

    void Run();  // 阻塞主循环

    // 供响应线程调用：通知 IO 线程开启 fd 的 EPOLLOUT
    void NotifyWrite(int fd);

private:
    void HandleAccept();
    void HandleWakeup();
    void HandleTimer();
    void EnableWriteInIoThread(int fd);

    void HandleRead(int fd);
    void HandleWrite(int fd);
    void CloseConn(int fd);

private:
    TcpListener listener_;
    EpollPoller poller_;

    ConnectionManager* mgr_;
    ThreadPool* pool_;
    IpcClient* ipc_;

    WakeupFd wakeup_;
    TimerFd timer_;  
    FdQueue pending_writes_;

    FrontRtMonitor* rt_ = nullptr;
    uint16_t port_;

    int login_timeout_ms_;   
    int tick_ms_;  
    int heartbeat_timeout_ms_;
    std::map<GwFragKey, GwFragEntry> gw_2001_cache_;
};



