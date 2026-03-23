#include "net/tcp_connection.h"

#include <sys/socket.h>
#include <errno.h>
#include <time.h>

static uint64_t NowMsMonotonic() {
    timespec ts{};
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000ull + (uint64_t)ts.tv_nsec / 1000000ull;
}

// 构造：记录 accept_ms / last_active_ms
TcpConnection::TcpConnection(Socket sock, std::string peer_ip, uint64_t conn_uid)
    : sock_(std::move(sock)), peer_ip_(std::move(peer_ip)), conn_uid_(conn_uid) {
    const uint64_t now = NowMsMonotonic();
    accept_ms_.store(now);
    last_active_ms_.store(now);
    logged_in_.store(false);
}

void TcpConnection::AppendOut(const uint8_t* data, size_t len) {
    if (len == 0) return;
    std::lock_guard<std::mutex> lk(out_mu_);
    out_buf_.insert(out_buf_.end(), data, data + len);
}


TcpConnection::FlushResult TcpConnection::FlushOut(size_t* out_bytes_sent) {
    if (out_bytes_sent) *out_bytes_sent = 0;

    std::lock_guard<std::mutex> lk(out_mu_);

    while (out_off_ < out_buf_.size()) {
        const uint8_t* p = out_buf_.data() + out_off_;
        const size_t left = out_buf_.size() - out_off_;

        ssize_t n = ::send(fd(), p, left, 0);
        if (n > 0) {
            out_off_ += static_cast<size_t>(n);
            if (out_bytes_sent) *out_bytes_sent += static_cast<size_t>(n);
            continue;
        }

        if (n == 0) {
            // send 返回 0：认为连接不可恢复
            return FlushResult::kFatal;
        }

        // n < 0
        if (errno == EINTR) {
            continue;  // [ADD] 被信号打断，重试
        }
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return FlushResult::kAgain;  // 仍有数据待发
        }

        // 其它错误：认为连接不可恢复（EPIPE/ECONNRESET等）
        return FlushResult::kFatal;
    }

    // 发完清空
    out_buf_.clear();
    out_off_ = 0;
    return FlushResult::kDone;
}


void TcpConnection::AppendIn(const uint8_t* data, size_t len) {
    if (len == 0) return;
    in_buf_.insert(in_buf_.end(), data, data + len);
}

// 从输入缓冲尝试拆出一个完整协议包
bool TcpConnection::TryPopDecoded(DecodedPacket& out) {
    return ProtocolCodec::TryDecodeOne(in_buf_, out);
}

void TcpConnection::ClearInBuf() { 
    in_buf_.clear(); 
}

void TcpConnection::Close() {
    sock_.Close();
}
