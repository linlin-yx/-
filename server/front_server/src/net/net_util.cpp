#include "net/net_util.h"

#include <fcntl.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <cstring>

namespace net {

	bool SetNonBlocking(int fd) {
		int flags = fcntl(fd, F_GETFL, 0);
		if (flags < 0) return false;
		return fcntl(fd, F_SETFL, flags | O_NONBLOCK) == 0;
	}

	bool SetReuseAddr(int fd) {
		int yes = 1;
		return setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) == 0;
	}

	bool SetTcpNoDelay(int fd) {
		int yes = 1;
		return setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &yes, sizeof(yes)) == 0;
	}

}  // namespace net

std::string SockaddrToIp(const sockaddr_storage& ss) {
	char buf[INET6_ADDRSTRLEN] = { 0 };

	if (ss.ss_family == AF_INET) {
		const sockaddr_in* a = reinterpret_cast<const sockaddr_in*>(&ss);
		inet_ntop(AF_INET, &a->sin_addr, buf, sizeof(buf));
		return std::string(buf);
	}
	if (ss.ss_family == AF_INET6) {
		const sockaddr_in6* a = reinterpret_cast<const sockaddr_in6*>(&ss);
		inet_ntop(AF_INET6, &a->sin6_addr, buf, sizeof(buf));
		return std::string(buf);
	}
	return "0.0.0.0";
}
