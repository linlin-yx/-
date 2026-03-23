#include "thread/thread_pool.h"

ThreadPool::ThreadPool(size_t nthreads) : stop_(false) {
    workers_.reserve(nthreads);
    for (size_t i = 0; i < nthreads; ++i) {
        workers_.emplace_back([this] { WorkerLoop(); });
    }
}

ThreadPool::~ThreadPool() {
    {
        std::lock_guard<std::mutex> lk(mu_);
        stop_ = true;
    }
    cv_.notify_all();
    for (auto& t : workers_) {
        if (t.joinable()) t.join();
    }
}

void ThreadPool::Submit(std::function<void()> fn) {
    {
        std::lock_guard<std::mutex> lk(mu_);
        q_.push(std::move(fn));
    }
    cv_.notify_one();
}

void ThreadPool::WorkerLoop() {
    while (true) {
        std::function<void()> task;
        {
            std::unique_lock<std::mutex> lk(mu_);
            cv_.wait(lk, [this] { return stop_ || !q_.empty(); });
            if (stop_ && q_.empty()) return;
            task = std::move(q_.front());
            q_.pop();
        }
        task();
    }
}
