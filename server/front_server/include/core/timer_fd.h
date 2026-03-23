#pragma once
#include <cstdint>

/*
 * TimerFd：timerfd 周期定时器封装
 * - 用于把“周期任务”融入 epoll，由 IO 线程统一处理
 * - Step12：每 tick_ms 扫描连接，踢掉超时未登录连接
 */
class TimerFd {
public:
    TimerFd();
    ~TimerFd();

    int fd() const { return fd_; }

    // 启动周期定时器（毫秒）
    void StartPeriodic(int interval_ms);

    // 读空 tick 计数，避免 epoll 重复触发
    void ReadAll();

private:
    int fd_;
};
