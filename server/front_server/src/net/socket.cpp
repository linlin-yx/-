#include "net/socket.h"
#include "net/net_util.h"

#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <unistd.h>

Socket::~Socket() { Close(); }

Socket::Socket(Socket&& other) noexcept : fd_(other.fd_) {
    other.fd_ = -1;
}

Socket& Socket::operator=(Socket&& other) noexcept {
    if (this != &other) {
        Close();
        fd_ = other.fd_;
        other.fd_ = -1;
    }
    return *this;
}

int Socket::Release() {
    int t = fd_;
    fd_ = -1;
    return t;
}

void Socket::Close() {
    if (fd_ >= 0) {
        ::close(fd_);
        fd_ = -1;
    }
}

Socket Socket::CreateTcp() {
    int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    return Socket(fd);
}

bool Socket::BindAny(uint16_t port) {
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);
    return ::bind(fd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == 0;
}

bool Socket::Listen(int backlog) {
    return ::listen(fd_, backlog) == 0;
}

Socket Socket::Accept(std::string* out_peer_ip) {
    sockaddr_storage ss{};
    socklen_t len = sizeof(ss);

    int cfd = ::accept4(fd_, reinterpret_cast<sockaddr*>(&ss), &len,
        SOCK_NONBLOCK | SOCK_CLOEXEC);
    if (cfd < 0) return Socket();  // 你 Socket 空对象语义按你工程实现

    if (out_peer_ip) *out_peer_ip = SockaddrToIp(ss);
    return Socket(cfd);
}

bool Socket::SetReuseAddr(bool on) {
    int v = on ? 1 : 0;
    return ::setsockopt(fd_, SOL_SOCKET, SO_REUSEADDR, &v, sizeof(v)) == 0;
}

bool Socket::SetTcpNoDelay(bool on) {
    int v = on ? 1 : 0;
    return ::setsockopt(fd_, IPPROTO_TCP, TCP_NODELAY, &v, sizeof(v)) == 0;
}

bool Socket::SetNonBlocking(bool on) {
    int flags = ::fcntl(fd_, F_GETFL, 0);
    if (flags < 0) return false;
    if (on) flags |= O_NONBLOCK;
    else flags &= ~O_NONBLOCK;
    return ::fcntl(fd_, F_SETFL, flags) == 0;
}
