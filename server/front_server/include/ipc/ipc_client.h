#pragma once

#include <cstdint>
#include <vector>

#include "ipc/ipc_keys.h"
#include "ipc/shm_layout.h"
#include "ipc/sysv_msg_queue.h"
#include "ipc/sysv_sem.h"
#include "ipc/sysv_shm.h"
#include "ipc/slot_pool.h"

/*
 * IpcClient：前置进程使用的 IPC 入口封装
 *
 * 职责：
 * 1) 分配 req slot，写入请求 payload bytes
 * 2) 发送 REQ MQ 通知后置：告诉后置哪个 req_slot 可读
 * 3) 接收 RESP MQ 通知：拿到 resp_slot_idx 与 req_slot_idx
 * 4) 读取 resp slot 的 bytes
 * 5) 释放 resp slot + 释放 req slot（防止 slot 泄漏）
 *
 * 当前阶段：
 * - payload 仅当作 bytes，不解析业务协议，不依赖数据库字段
 */
class IpcClient {
public:
	IpcClient();

	// 发送请求：payload 为任意 bytes，返回 req_slot_idx（调试/统计用）
	uint32_t SendReq(const uint8_t* data, uint32_t len);

	// 阻塞等待一个响应：输出 resp bytes，同时释放对应 slot
	bool WaitResp(std::vector<uint8_t>& out);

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
