#include "core/connection_manager.h"
#include <vector>
#include <atomic>
static std::atomic<uint64_t> g_conn_uid{ 1 };
std::shared_ptr<TcpConnection> ConnectionManager::Add(Socket sock, std::string peer_ip) {
    uint64_t uid = g_conn_uid.fetch_add(1, std::memory_order_relaxed);
    auto conn = std::make_shared<TcpConnection>(std::move(sock), std::move(peer_ip), uid);
    const int fd = conn->fd();
    {
        std::lock_guard<std::mutex> lk(mu_);
        conns_[fd] = conn;
    }
    return conn;
}

std::shared_ptr<TcpConnection> ConnectionManager::Get(int fd) {
    std::lock_guard<std::mutex> lk(mu_);
    auto it = conns_.find(fd);
    if (it == conns_.end()) return nullptr;
    return it->second;  // 返回 shared_ptr 副本，出锁后仍然安全
}

void ConnectionManager::Remove(int fd) {
    std::lock_guard<std::mutex> lk(mu_);
    conns_.erase(fd);
}



std::vector<int> ConnectionManager::SnapshotFds() {
    std::vector<int> fds;
    std::lock_guard<std::mutex> lk(mu_);
    fds.reserve(conns_.size());
    for (auto& kv : conns_) fds.push_back(kv.first);
    return fds;
}

