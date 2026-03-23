#include "ipc/sysv_shm.h"

#include <sys/ipc.h>
#include <sys/shm.h>
#include <cerrno>
#include <cstring>
#include <stdexcept>

SysvShm::SysvShm(key_t key, size_t size, int perm)
    : key_(key), shmid_(-1), addr_(nullptr), size_(size), removed_(false) {
    // shmget：创建或获取共享内存段
    shmid_ = shmget(key_, size_, perm | IPC_CREAT);
    if (shmid_ < 0) {
        throw std::runtime_error(std::string("shmget failed: ") + std::strerror(errno));
    }
}

SysvShm::~SysvShm() {
    // 析构仅 Detach，避免误删共享内存影响其它进程
    try {
        Detach();
    }
    catch (...) {
    }
}

void* SysvShm::Attach() {
    if (addr_) return addr_;
    // shmat：将共享内存映射到进程地址空间
    addr_ = shmat(shmid_, nullptr, 0);
    if (addr_ == reinterpret_cast<void*>(-1)) {
        addr_ = nullptr;
        throw std::runtime_error(std::string("shmat failed: ") + std::strerror(errno));
    }
    return addr_;
}

void SysvShm::Detach() {
    if (!addr_) return;
    // shmdt：解除映射（不会删除共享内存对象）
    if (shmdt(addr_) != 0) {
        throw std::runtime_error(std::string("shmdt failed: ") + std::strerror(errno));
    }
    addr_ = nullptr;
}

bool SysvShm::Remove(key_t key) {
    errno = 0;
    // size 对已存在段会被忽略，但传 1 避免某些系统对 0 的兼容问题
    int id = ::shmget(key, 1, 0666);
    if (id < 0) {
        if (errno == ENOENT) return true;
        return false;
    }
    return ::shmctl(id, IPC_RMID, nullptr) == 0;
}

