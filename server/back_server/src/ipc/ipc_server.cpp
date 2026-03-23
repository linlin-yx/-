#include "ipc/ipc_server.h"

#include <cstring>
#include <sys/sem.h>

static inline bool HeaderLooksValid(const ShmLayout* shm) {
    return shm->header.magic == kShmMagic &&
        shm->header.version == 1 &&
        shm->header.req_cap == kReqCap &&
        shm->header.resp_cap == kRespCap;
}

IpcServer::IpcServer()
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

void IpcServer::InitShmIfNeeded() {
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

void IpcServer::InitSemIfNeeded() {
    const int semid = sem_.id();

    // 使用 GETVAL 判断是否已经初始化
    int req_mutex = semctl(semid, kSemReqMutex, GETVAL);
    int resp_mutex = semctl(semid, kSemRespMutex, GETVAL);

    // mutex 正常应为 1；若为 0 或负数，认为未初始化/异常，才进行 InitAll
    if (req_mutex <= 0 || resp_mutex <= 0) {
        sem_.InitAll({
            1, static_cast<unsigned short>(kReqCap),
            1, static_cast<unsigned short>(kRespCap),
            });
    }
    // free 可能为 0（slot 用满），不作为初始化依据，避免误重置
}

bool IpcServer::RecvReq(uint32_t& req_slot_idx) {
    IpcMsg msg{};
    req_mq_.Recv(&msg, sizeof(msg), 0);
    if (msg.mtype != 1 || msg.is_resp != 0) return false;
    req_slot_idx = msg.slot_idx;
    return true;
}

bool IpcServer::ReadReq(uint32_t req_slot_idx, std::vector<uint8_t>& out) {
    if (req_slot_idx >= kReqCap) return false;
    uint8_t buf[kSlotPayloadMax];
    uint32_t len = 0;
    pool_.ReadReq(static_cast<int>(req_slot_idx), buf, len);
    out.assign(buf, buf + len);
    return true;
}

bool IpcServer::SendResp(uint32_t req_slot_idx, const uint8_t* data, uint32_t len) {
    const int resp_idx = pool_.AllocResp();
    pool_.WriteResp(resp_idx, data, len);

    IpcMsg notify{};
    notify.mtype = 1;
    notify.is_resp = 1;
    notify.slot_idx = static_cast<uint32_t>(resp_idx);
    notify.req_slot_idx = req_slot_idx;  // 前置用于释放请求 slot
    resp_mq_.Send(&notify, sizeof(notify));
    return true;
}
