#pragma once
#include <cstdint>
#include <string>
#include "net/socket.h"

/*
 * TcpListener：监听 socket 封装
 *
 * 目的：
 * - Create/Bind/Listen 过程集中，避免散落在 EventLoop
 * - listener 的 fd 由 Socket RAII 管理
 */
class TcpListener {
public:
	TcpListener() = default;

	// 创建并启动监听（成功返回 true）
	bool Start(uint16_t port, int backlog);

	int fd() const { return sock_.fd(); }

	// accept 新连接
	Socket Accept(std::string* out_peer_ip);

private:
	Socket sock_;
};
