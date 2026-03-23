#include "ipc/slot_pool.h"

#include <algorithm>
#include <cstring>
#include <stdexcept>

int SlotPool::Alloc(ShmSlot* slots, uint32_t cap, int sem_mutex, int sem_free) {
    /*
     * 分配流程（固定语义）：
     * 1) P(sem_free)  ：等待直到存在空闲 slot（容量控制）
     * 2) P(sem_mutex) ：进入临界区，保护 slot 状态扫描与修改
     * 3) 找到 state==kFree 的 slot，标记为 kWriting（占用）
     * 4) V(sem_mutex) ：离开临界区
     *
     * 先 P(free) 再 P(mutex) 的原因：
     * - 若先拿 mutex 再等待 free，会导致其它线程无法释放 slot（容易形成锁等待）
     * - free 是“资源计数”，mutex 是“保护区”，先拿资源再进入保护区更合理
     */
    sem_->P(sem_free);
    sem_->P(sem_mutex);

    int found = -1;
    for (uint32_t i = 0; i < cap; ++i) {
        if (slots[i].state == static_cast<uint32_t>(SlotState::kFree)) {
            slots[i].state = static_cast<uint32_t>(SlotState::kWriting);
            slots[i].data_len = 0;
            found = static_cast<int>(i);
            break;
        }
    }

    sem_->V(sem_mutex);

    // 防御性处理：理论上 free 信号量保证至少能找到一个 slot
    if (found < 0) {
        sem_->V(sem_free);
        throw std::runtime_error("SlotPool::Alloc: no free slot found");
    }
    return found;
}

void SlotPool::Free(ShmSlot* slots, uint32_t cap, int idx, int sem_mutex, int sem_free) {
    if (idx < 0 || static_cast<uint32_t>(idx) >= cap) return;

    /*
     * 释放流程（固定语义）：
     * 1) P(mutex)  ：保护 slot 状态修改
     * 2) state=kFree，清空 data_len
     * 3) V(mutex)
     * 4) V(free)   ：归还容量计数
     *
     * 必须“先标记可用，再 V(free)”：
     * - 若先 V(free)，可能出现“计数增加但 slot 仍不可用”的竞态
     */
    sem_->P(sem_mutex);
    slots[idx].state = static_cast<uint32_t>(SlotState::kFree);
    slots[idx].data_len = 0;
    sem_->V(sem_mutex);

    sem_->V(sem_free);
}

int SlotPool::AllocReq() {
    return Alloc(shm_->req, kReqCap, kSemReqMutex, kSemReqFree);
}

void SlotPool::FreeReq(int idx) {
    Free(shm_->req, kReqCap, idx, kSemReqMutex, kSemReqFree);
}

int SlotPool::AllocResp() {
    return Alloc(shm_->resp, kRespCap, kSemRespMutex, kSemRespFree);
}

void SlotPool::FreeResp(int idx) {
    Free(shm_->resp, kRespCap, idx, kSemRespMutex, kSemRespFree);
}

void SlotPool::WriteReq(int idx, const uint8_t* data, uint32_t len) {
    if (idx < 0 || static_cast<uint32_t>(idx) >= kReqCap) return;

    /*
     * 写入请求数据：
     * - len 超过 kSlotPayloadMax 时自动截断，防止越界写
     * - 写入完成后，将 state 设置为 kReady，表示可被对方读取
     */
    auto& s = shm_->req[idx];
    const uint32_t n = std::min(len, kSlotPayloadMax);
    if (n > 0 && data) std::memcpy(s.data, data, n);
    s.data_len = n;
    s.state = static_cast<uint32_t>(SlotState::kReady);
}

void SlotPool::ReadReq(int idx, uint8_t* out, uint32_t& len) {
    if (idx < 0 || static_cast<uint32_t>(idx) >= kReqCap) { len = 0; return; }

    /*
     * 读取请求数据：
     * - 读取 data_len 指定的有效字节
     * - 不负责释放 slot：释放时机由业务流程决定（对方处理完成后释放）
     */
    auto& s = shm_->req[idx];
    const uint32_t n = std::min(s.data_len, kSlotPayloadMax);
    if (out && n > 0) std::memcpy(out, s.data, n);
    len = n;
}

void SlotPool::WriteResp(int idx, const uint8_t* data, uint32_t len) {
    if (idx < 0 || static_cast<uint32_t>(idx) >= kRespCap) return;

    // 写入响应数据，语义与 WriteReq 相同
    auto& s = shm_->resp[idx];
    const uint32_t n = std::min(len, kSlotPayloadMax);
    if (n > 0 && data) std::memcpy(s.data, data, n);
    s.data_len = n;
    s.state = static_cast<uint32_t>(SlotState::kReady);
}

void SlotPool::ReadResp(int idx, uint8_t* out, uint32_t& len) {
    if (idx < 0 || static_cast<uint32_t>(idx) >= kRespCap) { len = 0; return; }

    // 读取响应数据，语义与 ReadReq 相同
    auto& s = shm_->resp[idx];
    const uint32_t n = std::min(s.data_len, kSlotPayloadMax);
    if (out && n > 0) std::memcpy(out, s.data, n);
    len = n;
}
