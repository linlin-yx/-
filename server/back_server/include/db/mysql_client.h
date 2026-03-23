#pragma once
#include <mysql/mysql.h>


#include <cstdint>
#include <string>

/*
 * MysqlClient：单连接 RAII（通用 DB 能力层）
 *
 * 只提供通用能力：
 * - Connect / Escape / Exec
 * - Query（返回结果集）
 * - QueryScalarUInt64（查询单个 uint64 标量）
 *
 * 不包含任何业务语义（例如 VerifyLogin / QueryUser... 都应进入 DAO）
 */
class MysqlClient {
public:
    class Result {
    public:
        Result() : res_(nullptr) {}
        explicit Result(MYSQL_RES* r) : res_(r) {}
        ~Result() { Reset(nullptr); }

        Result(const Result&) = delete;
        Result& operator=(const Result&) = delete;

        Result(Result&& other) noexcept : res_(other.res_) { other.res_ = nullptr; }
        Result& operator=(Result&& other) noexcept {
            if (this != &other) {
                Reset(nullptr);
                res_ = other.res_;
                other.res_ = nullptr;
            }
            return *this;
        }

        MYSQL_RES* get() const { return res_; }
        explicit operator bool() const { return res_ != nullptr; }

        void Reset(MYSQL_RES* r) {
            if (res_) mysql_free_result(res_);
            res_ = r;
        }

    private:
        MYSQL_RES* res_;
    };

    MysqlClient();
    ~MysqlClient();

    MysqlClient(const MysqlClient&) = delete;
    MysqlClient& operator=(const MysqlClient&) = delete;

    bool Connect(const std::string& host,
        uint16_t port,
        const std::string& user,
        const std::string& pass,
        const std::string& db,
        const std::string& charset = "utf8mb4");

    bool Alive() const { return conn_ != nullptr; }

    // 拼 SQL 时转义（最小防注入）
    std::string Escape(const std::string& s);

    // 执行非 SELECT（INSERT/UPDATE/DDL）
    bool Exec(const std::string& sql);

    // 执行 SELECT，返回结果集（res 由 Result RAII 管理）
    bool Query(const std::string& sql, Result& out_res);

    // 执行 SELECT，读取第一行第一列为 uint64（无行则 out=0，返回 true）
    bool QueryScalarUInt64(const std::string& sql, uint64_t& out);

    // 读取第一行第一列为 int32（无行则 out=0，返回 true）
    bool QueryScalarInt32(const std::string& sql, int32_t& out);

    //读取第一行第一列为 string（无行则 out=""，返回 true）
    bool QueryScalarString(const std::string& sql, std::string& out);


    const char* LastError() const;

private:
    MYSQL* conn_;
};
