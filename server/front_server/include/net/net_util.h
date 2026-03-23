#pragma once
#include <cstdint>
#include <string>
#include <sys/socket.h>
namespace net {

	// 设置 fd 为非阻塞
	bool SetNonBlocking(int fd);

	// 设置 SO_REUSEADDR
	bool SetReuseAddr(int fd);

	// 关闭 Nagle（可选）
	bool SetTcpNoDelay(int fd);


}  // namespace net

std::string SockaddrToIp(const sockaddr_storage& ss);
