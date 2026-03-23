#pragma once
#include <memory>
#include <mutex>
#include <unordered_map>

#include "net/socket.h"
#include "net/tcp_connection.h"

/*
 * ConnectionManager：管理 fd -> TcpConnection 映射
 *
 *加锁原因
 * - IO 线程：accept/remove 会修改 conns_
 * - RespLoop 线程：Get() 查找连接并 AppendOut()
 * 若无锁，会触发 data race（偶发崩溃/丢响应/未定义行为）
 */
class ConnectionManager {
public:
	ConnectionManager() = default;

	// 创建并登记连接（由 accept/IO 线程调用）
	std::shared_ptr<TcpConnection> Add(Socket sock, std::string peer_ip);

	// 查找连接（RespLoop/IO 线程都可能调用）
	std::shared_ptr<TcpConnection> Get(int fd);

	// 删除连接（IO 线程调用）
	void Remove(int fd);

	//IO 线程定时扫描用：取一个 fd 快照（避免长时间持锁）
	std::vector<int> SnapshotFds();

private:
	std::mutex mu_;
	std::unordered_map<int, std::shared_ptr<TcpConnection>> conns_;
};
