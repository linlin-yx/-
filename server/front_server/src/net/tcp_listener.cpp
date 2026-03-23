#include "net/tcp_listener.h"

bool TcpListener::Start(uint16_t port, int backlog) {
	sock_ = Socket::CreateTcp();
	if (!sock_.valid()) return false;

	sock_.SetReuseAddr(true);

	if (!sock_.BindAny(port)) return false;
	if (!sock_.Listen(backlog)) return false;

	// 监听 fd 必须非阻塞（epoll accept 循环依赖）
	sock_.SetNonBlocking(true);
	return true;
}

Socket TcpListener::Accept(std::string* out_peer_ip) {
	return sock_.Accept(out_peer_ip);   // [STEP10-2 FIX]
}
