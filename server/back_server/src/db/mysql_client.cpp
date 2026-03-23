#include "db/mysql_client.h"

#include <cstdlib>
#include <cstring>

MysqlClient::MysqlClient() : conn_(nullptr) {}

MysqlClient::~MysqlClient() {
    if (conn_) {
        mysql_close(conn_);
        conn_ = nullptr;
    }
}

bool MysqlClient::Connect(const std::string& host,
    uint16_t port,
    const std::string& user,
    const std::string& pass,
    const std::string& db,
    const std::string& charset) {
    conn_ = mysql_init(nullptr);
    if (!conn_) return false;

    unsigned int timeout = 3;
    mysql_options(conn_, MYSQL_OPT_CONNECT_TIMEOUT, &timeout);

    my_bool reconnect = 1;
    mysql_options(conn_, MYSQL_OPT_RECONNECT, &reconnect);

    if (!mysql_real_connect(conn_,
        host.c_str(),
        user.c_str(),
        pass.c_str(),
        db.c_str(),
        port,
        nullptr,
        0)) {
        mysql_close(conn_);
        conn_ = nullptr;
        return false;
    }

    mysql_set_character_set(conn_, charset.c_str());
    return true;
}

std::string MysqlClient::Escape(const std::string& s) {
    if (!conn_) return "";
    std::string out;
    out.resize(s.size() * 2 + 1);
    unsigned long n = mysql_real_escape_string(conn_, &out[0], s.data(),
        static_cast<unsigned long>(s.size()));
    out.resize(n);
    return out;
}

bool MysqlClient::Exec(const std::string& sql) {
    if (!conn_) return false;
    return mysql_query(conn_, sql.c_str()) == 0;
}

bool MysqlClient::Query(const std::string& sql, Result& out_res) {
    if (!conn_) return false;

    if (mysql_query(conn_, sql.c_str()) != 0) return false;

    // SELECT 才会有结果集；非 SELECT store_result 可能返回 nullptr
    if (mysql_field_count(conn_) == 0) {
        out_res.Reset(nullptr);
        return true;
    }

    MYSQL_RES* res = mysql_store_result(conn_);
    if (!res) return false;

    out_res.Reset(res);
    return true;
}

bool MysqlClient::QueryScalarUInt64(const std::string& sql, uint64_t& out) {
    out = 0;
    Result res;
    if (!Query(sql, res)) return false;

    if (!res.get()) {
        // 没有结果集（理论上不应该用在 SELECT 标量，但容错）
        return true;
    }

    MYSQL_ROW row = mysql_fetch_row(res.get());
    if (row && row[0]) {
        out = static_cast<uint64_t>(std::strtoull(row[0], nullptr, 10));
    }
    return true;
}

const char* MysqlClient::LastError() const {
    if (!conn_) return "mysql conn is null";
    return mysql_error(conn_);
}


bool MysqlClient::QueryScalarInt32(const std::string& sql, int32_t& out) {
    out = 0;
    Result res;
    if (!Query(sql, res)) return false;

    if (!res.get()) {
        // 没有结果集（容错）
        return true;
    }

    MYSQL_ROW row = mysql_fetch_row(res.get());
    if (row && row[0]) {
        out = static_cast<int32_t>(std::strtol(row[0], nullptr, 10));
    }
    return true;
}

bool MysqlClient::QueryScalarString(const std::string& sql, std::string& out) {
    out.clear();
    Result res;
    if (!Query(sql, res)) return false;

    if (!res.get()) {
        return true;
    }

    MYSQL_ROW row = mysql_fetch_row(res.get());
    if (row && row[0]) {
        out.assign(row[0]);
    }
    return true;
}
