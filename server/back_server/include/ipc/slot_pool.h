#pragma once
#include "shm_layout.h"
#include "sysv_sem.h"

/*
 * SlotPool：slot 分配/释放的唯一入口（固定并发语义）
 *
 * 核心原则：
 * 1) free 信号量负责容量控制：保证不会分配超过 slot 数量
 * 2) mutex 信号量保护 slot.state 修改：防止并发扫描/并发占用导致同一 slot 被多次分配
 *
 * 约束：
 * - 禁止业务层直接 semop
 * - 禁止业务层直接扫描 shm->req/resp
 * - 必须通过 SlotPool 完成 Alloc/Write/Read/Free
 */
class SlotPool {
public:
	SlotPool(ShmLayout* shm, SysvSem* sem) : shm_(shm), sem_(sem) {}

	// 分配请求 slot（写请求时使用）
	int  AllocReq();
	// 释放请求 slot（对方处理完成后释放）
	void FreeReq(int idx);

	// 分配响应 slot（写响应时使用）
	int  AllocResp();
	// 释放响应 slot（对方读取完成后释放）
	void FreeResp(int idx);

	// 写入/读取 payload：当前阶段 payload 为任意 bytes
	// len 会自动截断到 kSlotPayloadMax，避免越界写
	void WriteReq(int idx, const uint8_t* data, uint32_t len);
	void ReadReq(int idx, uint8_t* out, uint32_t& len);

	void WriteResp(int idx, const uint8_t* data, uint32_t len);
	void ReadResp(int idx, uint8_t* out, uint32_t& len);

private:
	// Alloc/Free 内部通用实现：
	// - Alloc：P(free) -> P(mutex) -> 找 kFree -> 标记 kWriting -> V(mutex)
	// - Free ：P(mutex) -> 标记 kFree -> V(mutex) -> V(free)
	int  Alloc(ShmSlot* slots, uint32_t cap, int sem_mutex, int sem_free);
	void Free(ShmSlot* slots, uint32_t cap, int idx, int sem_mutex, int sem_free);

private:
	ShmLayout* shm_;  // 共享内存起始地址（映射后的指针）
	SysvSem* sem_;    // 信号量集，用于并发控制
};
