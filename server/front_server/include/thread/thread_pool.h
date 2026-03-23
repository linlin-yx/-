#pragma once
#include <condition_variable>
#include <functional>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

class ThreadPool {
public:
	explicit ThreadPool(size_t nthreads);
	~ThreadPool();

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
