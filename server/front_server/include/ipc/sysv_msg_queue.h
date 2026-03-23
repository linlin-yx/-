#pragma once
#include <sys/types.h>
#include <cstddef>

/*
 * 
 ：System V 消息队列封装
 *
 * 设计定位：
 * - 只用于“事件通知”，消息体尽量小
 * - 真正数据通过共享内存 slot 传递
 *
 * 注意：
 * - msgsnd/msgrcv 的长度参数不包含 long mtype
 * - 本封装 Send/Recv 传入的 len 为结构体总大小（包含 mtype）
 */
class SysvMsgQueue {
public:
	SysvMsgQueue(key_t key, int perm);
	~SysvMsgQueue();

	// 发送消息（len 为结构体总大小，包含 long mtype）
	void Send(const void* msg, size_t len);

	// 接收消息（len 为结构体总大小，包含 long mtype）
	// type=0 表示接收任意类型
	ssize_t Recv(void* msg, size_t len, long type = 0);

	// 删除消息队列（IPC_RMID）
	static bool Remove(key_t key);

	int id() const { return msqid_; }

private:
	key_t key_;
	int msqid_;
	bool removed_;
};
