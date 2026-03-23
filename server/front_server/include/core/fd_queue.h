#pragma once
#include <mutex>
#include <queue>
#include <vector>

/*
 * FdQueue：线程安全队列
 * - 用于跨线程传递“需要开启写事件的 fd”
 *
 * 使用方式：
 * - 响应线程：Push(fd)
 * - IO线程：DrainAll(vector<int>&) 一次性取出全部 fd（减少锁竞争）
 */
class FdQueue {
public:
    void Push(int fd) {
        std::lock_guard<std::mutex> lk(mu_);
        q_.push(fd);
    }

    void DrainAll(std::vector<int>& out) {
        out.clear();
        std::lock_guard<std::mutex> lk(mu_);
        while (!q_.empty()) {
            out.push_back(q_.front());
            q_.pop();
        }
    }

private:
    std::mutex mu_;
    std::queue<int> q_;
};
