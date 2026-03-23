#include "ipc/sysv_msg_queue.h"

#include <sys/ipc.h>
#include <sys/msg.h>
#include <cerrno>
#include <cstring>
#include <stdexcept>

SysvMsgQueue::SysvMsgQueue(key_t key, int perm)
    : key_(key), msqid_(-1), removed_(false) {
    // msgget：创建或获取消息队列
    msqid_ = msgget(key_, perm | IPC_CREAT);
    if (msqid_ < 0) {
        throw std::runtime_error(std::string("msgget failed: ") + std::strerror(errno));
    }
}

SysvMsgQueue::~SysvMsgQueue() {}

void SysvMsgQueue::Send(const void* msg, size_t len) {
    // msgsnd：长度不包含 mtype（long）
    if (len < sizeof(long)) {
        throw std::runtime_error("msgsnd: invalid msg length");
    }
    if (msgsnd(msqid_, msg, len - sizeof(long), 0) != 0) {
        throw std::runtime_error(std::string("msgsnd failed: ") + std::strerror(errno));
    }
}

ssize_t SysvMsgQueue::Recv(void* msg, size_t len, long type) {
    // msgrcv：长度不包含 mtype（long）
    if (len < sizeof(long)) {
        throw std::runtime_error("msgrcv: invalid msg length");
    }
    const ssize_t n = msgrcv(msqid_, msg, len - sizeof(long), type, 0);
    if (n < 0) {
        throw std::runtime_error(std::string("msgrcv failed: ") + std::strerror(errno));
    }
    return n;
}

bool SysvMsgQueue::Remove(key_t key) {
    errno = 0;
    int id = ::msgget(key, 0666);
    if (id < 0) {
        // 不存在：视为已清理
        if (errno == ENOENT) return true;
        return false;
    }
    return ::msgctl(id, IPC_RMID, nullptr) == 0;
}
