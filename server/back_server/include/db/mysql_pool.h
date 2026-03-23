#pragma once
#include "db/mysql_client.h"

#include <condition_variable>
#include <memory>
#include <mutex>
#include <queue>
#include <utility>
#include <string>

/*
 * MysqlPool：简易连接池
 *
 * - Acquire()：拿一条连接（RAII，析构自动归还）
 * - 多线程安全：后置 worker 并发取连接
 */
struct DbConfig {
    std::string host = "127.0.0.1";
    uint16_t port = 3306;
    std::string user = "root";
    std::string pass = "Password_123";
    std::string db = "OMO250704";
};

class MysqlPool {
public:
    class Guard {
    public:
        Guard(MysqlPool* pool, MysqlClient* cli) : pool_(pool), cli_(cli) {}
        ~Guard();

        MysqlClient* get() const { return cli_; }
        MysqlClient& operator*() const { return *cli_; }
        MysqlClient* operator->() const { return cli_; }

        Guard(const Guard&) = delete;
        Guard& operator=(const Guard&) = delete;

        // 支持移动（move-only）
        Guard(Guard&& other) noexcept : pool_(other.pool_), cli_(other.cli_) {
            other.pool_ = nullptr;
            other.cli_ = nullptr;
        }

        // 支持移动赋值
        Guard& operator=(Guard&& other) noexcept {
            if (this != &other) {
                // 先释放自己持有的连接
                if (pool_ && cli_) {
                    pool_->Release(cli_);
                }
                pool_ = other.pool_;
                cli_ = other.cli_;
                other.pool_ = nullptr;
                other.cli_ = nullptr;
            }
            return *this;
        }

    private:
        MysqlPool* pool_;
        MysqlClient* cli_;
    };

    friend class Guard;

    MysqlPool() : stop_(false) {}

    bool Init(const DbConfig& cfg, size_t pool_size);

    Guard Acquire();

private:
    void Release(MysqlClient* cli);

private:
    std::mutex mu_;
    std::condition_variable cv_;
    std::queue<std::unique_ptr<MysqlClient>> q_;
    DbConfig cfg_;
    bool stop_;
};
