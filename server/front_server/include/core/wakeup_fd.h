#pragma once
#include <cstdint>

/*
 * WakeupFd：eventfd 封装
 *
 * 设计目的：
 * - 响应线程写入 eventfd，唤醒 epoll_wait
 * - IO线程读取 eventfd，清空可读状态，并处理待写 fd 列表
 *
 * 注意：
 * - eventfd 是 Linux 特性，只适用于 Linux 环境
 */
class WakeupFd {
public:
	WakeupFd();
	~WakeupFd();

	int fd() const { return fd_; }

	// 写入一个计数（默认 1），用于唤醒
	void Write(uint64_t v = 1);

	// IO线程读取并清空计数，避免 epoll 重复触发
	void ReadAll();

private:
	int fd_;
};
