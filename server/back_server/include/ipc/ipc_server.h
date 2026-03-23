#pragma once

#include <cstdint>
#include <vector>


#include "ipc/shm_layout.h"
#include "ipc/ipc_keys.h"
#include "ipc/sysv_msg_queue.h"
#include "ipc/sysv_sem.h"
#include "ipc/sysv_shm.h"
#include "ipc/slot_pool.h"

/*
 * IpcServer：后置进程使用的 IPC 入口封装
 * - 收请求 MQ（REQ）
 * - 读共享内存 req slot
 * - 写共享内存 resp slot
 * - 发响应 MQ（RESP）
 */
class IpcServer {
public:
	IpcServer();
	bool RecvReq(uint32_t& req_slot_idx);
	bool ReadReq(uint32_t req_slot_idx, std::vector<uint8_t>& out);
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
