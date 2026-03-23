#include "app/back_app.h"
#include "ipc/ipc_keys.h"
#include "ipc/sysv_msg_queue.h"
#include "ipc/sysv_sem.h"
#include "ipc/sysv_shm.h"

#include <cstdlib>
#include <iostream>

/*
 * back_server.out
 *
 * 参数：
 * - argv[1] worker_threads（默认 4）
 */
int main(int argc, char** argv) {
    size_t workers = 4;
    bool reset_ipc = false;
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--reset-ipc") {
            reset_ipc = true;
            break;
        }
    }

    if (reset_ipc) {
        SysvMsgQueue::Remove(kReqMqKey);
        SysvMsgQueue::Remove(kRespMqKey);
        SysvSem::Remove(kSemKey);
        SysvShm::Remove(kShmKey);
    }
    if (argc >= 2) {
        int v = std::atoi(argv[1]);
        if (v > 0) workers = static_cast<size_t>(v);
    }

    std::cout << "[BACK] start. workers=" << workers << "\n";
    BackApp app(workers);
    app.Run();
    return 0;
}
