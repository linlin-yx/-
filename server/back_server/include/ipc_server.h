#pragma once

#include <cstdint>
#include <vector>

#include "ipc_keys.h"
#include "shm_layout.h"
#include "sysv_msg_queue.h"
#include "sysv_sem.h"
#include "sysv_shm.h"
#include "slot_pool.h"

/*
 * IpcServer（后置侧 IPC 入口）
 *
 * 职责：
 * 1) 从请求消息队列（REQ MQ）接收通知，拿到 req_slot_idx
 * 2) 从共享内存 req[req_slot_idx] 读取 payload bytes
 * 3) 分配 resp slot，写入 payload bytes（或处理结果 bytes）
 * 4) 向响应消息队列（RESP MQ）发送通知，携带：
 *    - resp_slot_idx（前置读响应）
 *    - req_slot_idx（前置释放请求 slot，防止泄漏）
 *
 * 注意：
 * - 当前阶段 payload 仅为 bytes，不解析协议，不依赖业务字段
 * - req slot 的释放由前置完成（后置只读不释放）
 * - resp slot 的释放也由前置完成（前置读完就释放）
 */
class IpcServer {
public:
	IpcServer();
	~IpcServer();

	// 阻塞接收一个请求通知，返回请求 slot 下标
	bool RecvReq(uint32_t& req_slot_idx);

	// 读取请求 slot 数据（bytes）
	bool ReadReq(uint32_t req_slot_idx, std::vector<uint8_t>& out);

	// 发送响应：将 data 写入 resp slot，并通知前置
	bool SendResp(uint32_t req_slot_idx, const uint8_t* data, uint32_t len);

private:
	void InitShmIfNeeded();
	void InitSemIfNeeded();

private:
	SysvShm shm_;
	SysvSem sem_;
	SysvMsgQueue req_mq_;
	SysvMsgQueue resp_mq_;

	ShmLayout* layout_;
	SlotPool pool_;
};
