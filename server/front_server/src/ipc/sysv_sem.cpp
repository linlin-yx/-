#include "ipc/sysv_sem.h"

#include <sys/ipc.h>
#include <sys/sem.h>
#include <cerrno>
#include <cstring>
#include <stdexcept>

union semun {
    int val;
    struct semid_ds* buf;
    unsigned short* array;
};

SysvSem::SysvSem(key_t key, int nsems, int perm)
    : key_(key), semid_(-1), nsems_(nsems), removed_(false) {
    // semget：创建或获取信号量集
    semid_ = semget(key_, nsems_, perm | IPC_CREAT);
    if (semid_ < 0) {
        throw std::runtime_error(std::string("semget failed: ") + std::strerror(errno));
    }
}

SysvSem::~SysvSem() {}

void SysvSem::InitAll(const std::vector<unsigned short>& values) {
    if (static_cast<int>(values.size()) != nsems_) {
        throw std::runtime_error("InitAll: values size != nsems");
    }
    // SETALL：一次性设置所有信号量初值
    semun arg;
    arg.array = const_cast<unsigned short*>(values.data());
    if (semctl(semid_, 0, SETALL, arg) != 0) {
        throw std::runtime_error(std::string("semctl(SETALL) failed: ") + std::strerror(errno));
    }
}

void SysvSem::P(int idx) {
    // semop：对单个信号量做 -1 操作，若资源不足将阻塞
    sembuf op{};
    op.sem_num = static_cast<unsigned short>(idx);
    op.sem_op = -1;
    op.sem_flg = 0;
    if (semop(semid_, &op, 1) != 0) {
        throw std::runtime_error(std::string("semop(P) failed: ") + std::strerror(errno));
    }
}

void SysvSem::V(int idx) {
    // semop：对单个信号量做 +1 操作，释放资源
    sembuf op{};
    op.sem_num = static_cast<unsigned short>(idx);
    op.sem_op = 1;
    op.sem_flg = 0;
    if (semop(semid_, &op, 1) != 0) {
        throw std::runtime_error(std::string("semop(V) failed: ") + std::strerror(errno));
    }
}

// [STEP11 ADD]
bool SysvSem::Remove(key_t key) {
    errno = 0;
    // nsems 对已存在的集合会被忽略，但传 1 最稳
    int id = ::semget(key, 1, 0666);
    if (id < 0) {
        if (errno == ENOENT) return true;
        return false;
    }
    // IPC_RMID：删除信号量集（semnum 参数无意义，这里传 0）
    return ::semctl(id, 0, IPC_RMID) == 0;
}
