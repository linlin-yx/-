#pragma once
#include <condition_variable>
#include <functional>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

/*
 * ThreadPool：固定线程数的任务执行器
 * - Submit(fn)：投递任务
 * - worker 线程循环取任务执行
 *
 * 用途：
 * - 后置主线程只负责收 MQ，不能阻塞在业务/DB
 * - 具体业务处理放在线程池执行
 */
class ThreadPool {
public:
	explicit ThreadPool(size_t nthreads);
	~ThreadPool();

	ThreadPool(const ThreadPool&) = delete;
	ThreadPool& operator=(const ThreadPool&) = delete;

	void Submit(std::function<void()> fn);

private:
	void WorkerLoop();

private:
	std::mutex mu_;
	std::condition_variable cv_;
	std::queue<std::function<void()>> q_;
	bool stop_;
	std::vector<std::thread> workers_;
};
