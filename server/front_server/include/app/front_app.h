#pragma once
#include <atomic>
#include <thread>

#include "core/connection_manager.h"
#include "thread/thread_pool.h"
#include "ipc/ipc_client.h"
#include "io/event_loop.h"
#include "app/front_config.h"
#include "infra/logger.h"
#include "infra/stats.h"
#include "infra/front_rt_monitor.h"

class FrontApp {
public:
    explicit FrontApp(const FrontConfig& cfg);
    ~FrontApp();

    void Run();

private:
    void RespLoop();
    void RtLoop();   // [ADD] 实时日志线程函数

private:
    std::atomic<bool> running_{ true };

    uint16_t port_ = 9000;
    size_t workers_ = 4;

    ConnectionManager mgr_;
    ThreadPool pool_;
    IpcClient ipc_;

    // rt_ 先构造，再传给 EventLoop
    Stats stats_;
    FrontRtMonitor rt_{ &stats_ };

    //EventLoop 依赖 mgr_/pool_/ipc_/rt_
    EventLoop loop_;

    std::thread resp_thread_;

    Logger rt_log_;
    std::thread rt_thread_;

    FrontConfig cfg_;

    std::string log_dir_ = "logs";
    int rt_interval_ms_ = 1000;
    int rt_topn_ = 50;

};
