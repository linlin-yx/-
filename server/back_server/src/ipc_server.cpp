#include "ipc_server.h"

#include <cstring>
#include <iostream>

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

IpcServer::~IpcServer() {
    // 仅 detach，不做 Remove：避免误删影响其它进程
    // 测试程序如果想清理，统一在测试结束时清理（或手动 ipcrm）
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
    // 简化做法：启动时直接按“标准初值” SETALL。
    // 若担心覆盖运行中的系统，可改成“检测是否已初始化”后再 init。
    sem_.InitAll({
        1, static_cast<unsigned short>(kReqCap),
        1, static_cast<unsigned short>(kRespCap),
        });
}

bool IpcServer::RecvReq(uint32_t& req_slot_idx) {
    IpcMsg msg{};
    req_mq_.Recv(&msg, sizeof(msg), 0);
    if (msg.mtype != 1 || msg.is_resp != 0) {
        return false;
    }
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
    // 1) 分配一个 resp slot
    const int resp_idx = pool_.AllocResp();
    pool_.WriteResp(resp_idx, data, len);

    // 2) 发送响应通知：告诉前置 resp slot_idx，同时告诉它释放哪个 req slot
    IpcMsg notify{};
    notify.mtype = 1;
    notify.is_resp = 1;
    notify.slot_idx = static_cast<uint32_t>(resp_idx);
    notify.req_slot_idx = req_slot_idx;
    resp_mq_.Send(&notify, sizeof(notify));

    return true;
}
