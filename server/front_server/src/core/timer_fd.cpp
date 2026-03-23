#include "core/timer_fd.h"

#include <sys/timerfd.h>
#include <unistd.h>
#include <cerrno>
#include <cstring>
#include <stdexcept>

TimerFd::TimerFd() : fd_(-1) {
    fd_ = timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK | TFD_CLOEXEC);
    if (fd_ < 0) {
        throw std::runtime_error(std::string("timerfd_create failed: ") + std::strerror(errno));
    }
}

TimerFd::~TimerFd() {
    if (fd_ >= 0) ::close(fd_);
}

void TimerFd::StartPeriodic(int interval_ms) {
    if (interval_ms <= 0) interval_ms = 1000;

    itimerspec its{};
    its.it_value.tv_sec = interval_ms / 1000;
    its.it_value.tv_nsec = (interval_ms % 1000) * 1000000;
    its.it_interval = its.it_value;

    if (timerfd_settime(fd_, 0, &its, nullptr) != 0) {
        throw std::runtime_error(std::string("timerfd_settime failed: ") + std::strerror(errno));
    }
}

void TimerFd::ReadAll() {
    uint64_t exp = 0;
    while (true) {
        ssize_t n = ::read(fd_, &exp, sizeof(exp));
        if (n == (ssize_t)sizeof(exp)) continue;
        break;
    }
}
