#pragma once
#include <sys/types.h>
#include <vector>

/*
 * SysvSem：System V 信号量集封装
 *
 * 用途：
 * - mutex：互斥保护临界区（扫描 slot、修改 slot.state）
 * - free ：容量控制（保证不会分配超过 slot 数量）
 *
 * 约束：
 * - 业务层禁止直接使用 semop/semctl
 * - 所有 P/V 必须通过该类或 SlotPool 进行
 */
class SysvSem {
public:
	SysvSem(key_t key, int nsems, int perm);
	~SysvSem();

	// 初始化全部信号量（建议只在系统启动阶段调用一次）
	// values.size() 必须等于 nsems
	void InitAll(const std::vector<unsigned short>& values);

	// P 操作：sem_op = -1（资源申请/进入临界区）
	void P(int idx);

	// V 操作：sem_op = +1（资源释放/退出临界区）
	void V(int idx);

	//删除指定 key 的信号量集（不存在也视为成功）
	static bool Remove(key_t key);


	int id() const { return semid_; }

private:
	key_t key_;
	int semid_;
	int nsems_;
	bool removed_;
};
