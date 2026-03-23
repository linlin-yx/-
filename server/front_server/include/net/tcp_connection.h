#pragma once
#include <cstdint>
#include <mutex>
#include <vector>
#include <atomic>
#include "net/socket.h"
#include "protocol/protocol_codec.h"
#include "protocol/proto_ipc.h"
/*
 * TcpConnection：连接对象
 *
 * 职责：
 * - 管理 client socket fd 的生命周期
 * - out_buf：待发送数据缓冲
 * - FlushOut：由 IO 线程在 EPOLLOUT 时调用，处理部分发送/EAGAIN/致命错误
 *
 * 设计理由：
 * - Step6 的 Connection 只管理 out_buf，但没有 fd 生命周期/错误语义
 * - Step7 把“连接”抽象为一个完整对象，便于后续协议解析与状态扩展
 */
class TcpConnection {
public:
    enum class FlushResult {
        kDone,   // 已全部发送完（可关闭 EPOLLOUT）
        kAgain,  // 仍有数据待发送（保持 EPOLLOUT）
        kFatal   // 连接不可恢复（应关闭连接）
    };

    explicit TcpConnection(Socket sock, std::string peer_ip, uint64_t conn_uid);

    //登录治理：accept 时间、最近活跃时间、是否已登录
    uint64_t accept_ms() const { return accept_ms_.load(); }
    uint64_t last_active_ms() const { return last_active_ms_.load(); }
    void MarkActive(uint64_t now_ms) { last_active_ms_.store(now_ms); }

    bool logged_in() const { return logged_in_.load(); }
    void SetLoggedIn(bool v) { logged_in_.store(v); }


    uint64_t conn_uid() const { return conn_uid_; }
    const std::string& peer_ip() const { return peer_ip_; }

    int fd() const { return sock_.fd(); }

    void AppendIn(const uint8_t* data, size_t len);
    // 从输入缓冲尝试拆出一个完整协议包
    bool TryPopDecoded(DecodedPacket& out);

    // 防止恶意连接无限堆积
    size_t InBufSize() const { return in_buf_.size(); }
    void ClearInBuf();

    // 将数据追加到发送缓冲（跨线程调用：响应线程写入）
    void AppendOut(const uint8_t* data, size_t len);

    // IO 线程调用：尝试发送 out_buf
    FlushResult FlushOut() {
        size_t dummy = 0;
        return FlushOut(&dummy);
    }

    FlushResult FlushOut(size_t* out_bytes_sent);

    // 关闭连接（IO 线程调用）
    void Close();

private:
    Socket sock_;

    std::mutex out_mu_;
    std::vector<uint8_t> out_buf_;
    std::string peer_ip_;
    size_t out_off_ = 0;  // 已发送偏移
    //输入缓冲（仅 IO 线程写/读，无需 mutex）
    std::vector<uint8_t> in_buf_;

    std::atomic<uint64_t> accept_ms_{ 0 };
    std::atomic<uint64_t> last_active_ms_{ 0 };
    std::atomic<bool> logged_in_{ false };

    uint64_t conn_uid_ = 0;

};
