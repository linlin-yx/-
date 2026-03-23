#pragma once
#include <sys/epoll.h>
#include <vector>

/*
 * EpollPoller：epoll 系统调用封装（只做 epoll_ctl / epoll_wait）
 *
 * 设计目标：
 * - 将 epoll 资源管理与事件等待集中起来
 * - EventLoop 负责“如何处理事件”，Poller 负责“如何等待/注册事件”
 */
class EpollPoller {
public:
	EpollPoller();
	~EpollPoller();

	EpollPoller(const EpollPoller&) = delete;
	EpollPoller& operator=(const EpollPoller&) = delete;

	int fd() const { return epfd_; }

	bool Add(int fd, uint32_t events);
	bool Mod(int fd, uint32_t events);
	bool Del(int fd);

	int Wait(std::vector<epoll_event>& out, int timeout_ms);

private:
	int epfd_;
};
