#include "io/epoll_poller.h"

#include <unistd.h>

EpollPoller::EpollPoller() : epfd_(-1) {
	epfd_ = ::epoll_create1(0);
}

EpollPoller::~EpollPoller() {
	if (epfd_ >= 0) ::close(epfd_);
}

bool EpollPoller::Add(int fd, uint32_t events) {
	epoll_event ev{};
	ev.events = events;
	ev.data.fd = fd;
	return ::epoll_ctl(epfd_, EPOLL_CTL_ADD, fd, &ev) == 0;
}

bool EpollPoller::Mod(int fd, uint32_t events) {
	epoll_event ev{};
	ev.events = events;
	ev.data.fd = fd;
	return ::epoll_ctl(epfd_, EPOLL_CTL_MOD, fd, &ev) == 0;
}

bool EpollPoller::Del(int fd) {
	return ::epoll_ctl(epfd_, EPOLL_CTL_DEL, fd, nullptr) == 0;
}

int EpollPoller::Wait(std::vector<epoll_event>& out, int timeout_ms) {
	out.resize(64);
	int n = ::epoll_wait(epfd_, out.data(), static_cast<int>(out.size()), timeout_ms);
	if (n < 0) return n;
	out.resize(n);
	return n;
}
