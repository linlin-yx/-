#include "ipc/ipc_client.h"

#include <sys/sem.h>
#include <cstring>
#include <stdexcept>

#ifndef __GNU_LIBRARY__
union semun {
    int val;
    struct semid_ds* buf;
    unsigned short* array;
};
#endif

static inline bool HeaderLooksValid(const ShmLayout* shm) {
    return shm->header.magic == kShmMagic &&
        shm->header.version == 1 &&
        shm->header.req_cap == kReqCap &&
        shm->header.resp_cap == kRespCap;
}

IpcClient::IpcClient()
    : shm_(kShmKey, sizeof(ShmLayout), kIpcPerm),
    sem_(kSemKey, kSemCount, kIpcPerm),
    req_mq_(kReqMqKey, kIpcPerm),
    resp_mq_(kRespMqKey, kIpcPerm),
    layout_(nullptr),
    pool_(nullptr, nullptr) {
    layout_ = reinterpret_cast<ShmLayout*>(shm_.Attach());
    InitShmIfNeeded();
    InitSemIfNeeded();
    pool_ = SlotPool(layout_, &sem_);
}

void IpcClient::InitShmIfNeeded() {
    // 若共享内存未初始化，则初始化 header 和 slots
    if (HeaderLooksValid(layout_)) return;

    std::memset(layout_, 0, sizeof(ShmLayout));
    layout_->header.magic = kShmMagic;
    layout_->header.version = 1;
    layout_->header.req_cap = kReqCap;
    layout_->header.resp_cap = kRespCap;

    for (uint32_t i = 0; i < kReqCap; ++i) {
        layout_->req[i].state = static_cast<uint32_t>(SlotState::kFree);
        layout_->req[i].slot_idx = i;
        layout_->req[i].data_len = 0;
    }
    for (uint32_t i = 0; i < kRespCap; ++i) {
        layout_->resp[i].state = static_cast<uint32_t>(SlotState::kFree);
        layout_->resp[i].slot_idx = i;
        layout_->resp[i].data_len = 0;
    }
}

void IpcClient::InitSemIfNeeded() {
    /*
     * 安全初始化策略：
     * - 若信号量值看起来为 0（可能首次启动或资源被清理后重建），则执行 InitAll
     * - 否则直接使用当前信号量，避免把运行中的系统计数重置
     */
    const int semid = sem_.id();

    int req_mutex = semctl(semid, kSemReqMutex, GETVAL);
    int req_free = semctl(semid, kSemReqFree, GETVAL);
    int resp_mutex = semctl(semid, kSemRespMutex, GETVAL);
    int resp_free = semctl(semid, kSemRespFree, GETVAL);

    if (req_mutex <= 0 || resp_mutex <= 0) {
        sem_.InitAll({
          1, static_cast<unsigned short>(kReqCap),
          1, static_cast<unsigned short>(kRespCap),
            });
        return;
    }

    // free 也允许为 0（slot 被占满的极端情况），不强行重置
    (void)req_free;
    (void)resp_free;
}

uint32_t IpcClient::SendReq(const uint8_t* data, uint32_t len) {
    // 1) 分配请求 slot
    const int req_idx = pool_.AllocReq();

    // 2) 写入请求 bytes
    pool_.WriteReq(req_idx, data, len);

    // 3) 通知后置：req_idx 可读
    IpcMsg m{};
    m.mtype = 1;
    m.is_resp = 0;
    m.slot_idx = static_cast<uint32_t>(req_idx);
    m.req_slot_idx = 0;  // req 消息该字段无意义，置 0
    req_mq_.Send(&m, sizeof(m));

    return static_cast<uint32_t>(req_idx);
}

bool IpcClient::WaitResp(std::vector<uint8_t>& out) {
    // 1) 阻塞等待响应通知
    IpcMsg r{};
    resp_mq_.Recv(&r, sizeof(r), 0);

    if (r.mtype != 1 || r.is_resp != 1) return false;
    if (r.slot_idx >= kRespCap) return false;

    // 2) 读取响应 slot 的 bytes
    uint8_t buf[kSlotPayloadMax];
    uint32_t len = 0;
    pool_.ReadResp(static_cast<int>(r.slot_idx), buf, len);
    out.assign(buf, buf + len);

    // 3) 释放响应 slot（前置读完就释放）
    pool_.FreeResp(static_cast<int>(r.slot_idx));

    // 4) 释放请求 slot（由响应消息携带 req_slot_idx 告知）
    if (r.req_slot_idx < kReqCap) {
        pool_.FreeReq(static_cast<int>(r.req_slot_idx));
    }

    return true;
}
