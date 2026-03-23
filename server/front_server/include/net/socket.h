#pragma once
#include <cstdint>
#include <string>
/*
 * Socket：最小 RAII socket 封装（fd 生命周期管理 + 常用 setopt）
 *
 * 设计目标：
 * - 只负责“资源管理 + 系统调用封装”，不包含业务逻辑
 * - move-only，避免 fd 被重复 close
 * - 后续 TcpListener/TcpConnection 组合使用
 */
class Socket {
public:
	Socket() : fd_(-1) {}
	explicit Socket(int fd) : fd_(fd) {}
	~Socket();

	Socket(const Socket&) = delete;
	Socket& operator=(const Socket&) = delete;

	Socket(Socket&& other) noexcept;
	Socket& operator=(Socket&& other) noexcept;

	int fd() const { return fd_; }
	bool valid() const { return fd_ >= 0; }

	// 释放 fd 所有权（用于把 fd 交给别的对象管理）
	int Release();

	// 关闭 socket（若已关闭则无动作）
	void Close();

	// 创建 TCP socket
	static Socket CreateTcp();

	// 绑定到 0.0.0.0:port
	bool BindAny(uint16_t port);

	// listen backlog
	bool Listen(int backlog);

	// accept 新连接（非阻塞下若无连接返回 invalid Socket）
	Socket Accept(std::string* out_peer_ip);

	// 常用 socket 选项
	bool SetReuseAddr(bool on);
	bool SetTcpNoDelay(bool on);
	bool SetNonBlocking(bool on);

private:
	int fd_;
};
