#include "core/wakeup_fd.h"

#include <sys/eventfd.h>
#include <unistd.h>
#include <cerrno>
#include <cstring>
#include <stdexcept>

WakeupFd::WakeupFd() : fd_(-1) {
    // EFD_NONBLOCK：read/write 不阻塞（避免线程卡死）
    // EFD_CLOEXEC ：exec 后自动关闭（工程习惯）
    fd_ = eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);
    if (fd_ < 0) {
        throw std::runtime_error(std::string("eventfd failed: ") + std::strerror(errno));
    }
}

WakeupFd::~WakeupFd() {
    if (fd_ >= 0) ::close(fd_);
}

void WakeupFd::Write(uint64_t v) {
    // eventfd 写入：将计数累加
    // 非阻塞下写失败通常是 fd 被关闭或极端情况，可按需加日志
    (void)::write(fd_, &v, sizeof(v));
}

void WakeupFd::ReadAll() {
    // eventfd 读出：返回累加值，并清空可读状态
    // 由于可能有多个 Write 累加，读一次后理论上已清空，但这里用循环更稳
    uint64_t v = 0;
    while (true) {
        ssize_t n = ::read(fd_, &v, sizeof(v));
        if (n == static_cast<ssize_t>(sizeof(v))) {
            continue;  // 若仍可读（极少），继续读直到 EAGAIN
        }
        break;
    }
}
