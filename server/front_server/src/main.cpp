#include "app/front_app.h"
#include "app/front_config.h"
#include "infra/logger.h"

#include "ipc/ipc_keys.h"
#include "ipc/sysv_msg_queue.h"
#include "ipc/sysv_sem.h"
#include "ipc/sysv_shm.h"

#include <iostream>

int main(int argc, char** argv) {
    FrontConfig cfg = LoadFrontConfig(argc, argv);

    if (cfg.reset_ipc) {
        SysvMsgQueue::Remove(kReqMqKey);
        SysvMsgQueue::Remove(kRespMqKey);
        SysvSem::Remove(kSemKey);
        SysvShm::Remove(kShmKey);
    }

    Logger boot;
    boot.Init(cfg.log_dir, "front_boot");
    LOGI(boot, "front start port=%u workers=%d login_timeout_sec=%d tick_ms=%d conf=%s",
        (unsigned)cfg.port, cfg.workers, cfg.login_timeout_sec, cfg.kick_scan_tick_ms, cfg.conf_path.c_str());

    FrontApp app(cfg);
    app.Run();
    return 0;
}
