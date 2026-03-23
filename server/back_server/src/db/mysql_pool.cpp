#include "db/mysql_pool.h"

MysqlPool::Guard::~Guard() {
    if (pool_ && cli_) {
        pool_->Release(cli_);
    }
}

bool MysqlPool::Init(const DbConfig& cfg, size_t pool_size) {
    cfg_ = cfg;

    for (size_t i = 0; i < pool_size; ++i) {
        std::unique_ptr<MysqlClient> cli(new MysqlClient());
        if (!cli->Connect(cfg.host, cfg.port, cfg.user, cfg.pass, cfg.db)) {
            return false;
        }
        q_.push(std::move(cli));
    }
    return true;
}

MysqlPool::Guard MysqlPool::Acquire() {
    std::unique_lock<std::mutex> lk(mu_);
    cv_.wait(lk, [this] { return !q_.empty(); });
    std::unique_ptr<MysqlClient> cli = std::move(q_.front());
    q_.pop();
    MysqlClient* raw = cli.release();
    //显式 move，避免 MSVC 走拷贝路径
    Guard g(this, raw);
    return std::move(g);

}

void MysqlPool::Release(MysqlClient* cli) {
    std::unique_ptr<MysqlClient> p(cli);
    {
        std::lock_guard<std::mutex> lk(mu_);
        q_.push(std::move(p));
    }
    cv_.notify_one();
}
