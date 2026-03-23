#pragma once
#include <sys/types.h>
#include <cstddef>

/*
 * SysvShm：System V 共享内存 RAII 封装
 *
 * 关键点：
 * - Attach/Detach 是“进程级行为”（映射/解除映射）
 * - Remove 是“系统级行为”（标记删除 IPC 对象）
 *
 * 为什么 Remove 不在析构里自动调用？
 * - 多进程可能同时使用同一段共享内存
 * - 某个进程析构自动 Remove 会影响其它仍在使用的进程
 * - 因此 Remove 只在测试/统一清理阶段显式调用
 */
class SysvShm {
public:
	SysvShm(key_t key, size_t size, int perm);
	~SysvShm();

	// 将共享内存映射到当前进程地址空间，返回映射地址
	void* Attach();

	// 解除映射（进程退出前可调用）
	void  Detach();

	//删除指定 key 的共享内存段（不存在也视为成功）
	static bool Remove(key_t key);


	int id() const { return shmid_; }
	void* addr() const { return addr_; }
	size_t size() const { return size_; }

private:
	key_t key_;
	int shmid_;
	void* addr_;
	size_t size_;
	bool removed_;
};
