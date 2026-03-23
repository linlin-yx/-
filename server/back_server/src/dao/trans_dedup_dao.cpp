#include "dao/trans_dedup_dao.h"
#include <cstdint>
#include <cstring>

static inline bool IsHexChar(char c) {
    return (c >= '0' && c <= '9') ||
        (c >= 'a' && c <= 'f') ||
        (c >= 'A' && c <= 'F');
}

std::string TransDedupDao::ToHex(const void* data, size_t len) {
    static const char* kHex = "0123456789ABCDEF";
    const uint8_t* p = static_cast<const uint8_t*>(data);
    std::string out;
    out.reserve(len * 2);
    for (size_t i = 0; i < len; ++i) {
        out.push_back(kHex[(p[i] >> 4) & 0xF]);
        out.push_back(kHex[p[i] & 0xF]);
    }
    return out;
}

bool TransDedupDao::FromHex(const std::string& hex, std::string& out_bytes) {
    out_bytes.clear();
    if (hex.empty()) return true;
    if (hex.size() % 2 != 0) return false;

    auto val = [](char c) -> uint8_t {
        if (c >= '0' && c <= '9') return uint8_t(c - '0');
        if (c >= 'a' && c <= 'f') return uint8_t(c - 'a' + 10);
        return uint8_t(c - 'A' + 10);
    };

    out_bytes.reserve(hex.size() / 2);
    for (size_t i = 0; i < hex.size(); i += 2) {
        char h = hex[i], l = hex[i + 1];
        if (!IsHexChar(h) || !IsHexChar(l)) return false;
        uint8_t b = (val(h) << 4) | val(l);
        out_bytes.push_back(static_cast<char>(b));
    }
    return true;
}

bool TransDedupDao::TryAcquire(MysqlClient& cli,
    uint64_t user_id,
    uint64_t trans_id,
    const std::string& func_id4,
    bool& out_acquired) {
    out_acquired = false;

    const std::string fid = cli.Escape(func_id4);

    // 如果你的表没有 created_at 字段，把 created_at / NOW() 两处删掉
    const std::string ins =
        "INSERT INTO trans_dedup(user_id, trans_id, func_id, resp_code, resp_body, created_at) VALUES("
        + std::to_string(user_id) + ","
        + std::to_string(trans_id) + ","
        "'" + fid + "',"
        "'PEND',"
        "''"         // 空 varbinary
        ",NOW());";

    if (cli.Exec(ins)) {
        out_acquired = true;
        return true;
    }

    // 插入失败：可能是重复 key，也可能是 DB 真错
    // 用 SELECT 1 判断是否已存在，存在则 follower，不存在则 DB 错
    uint64_t hit = 0;
    const std::string sel =
        "SELECT 1 FROM trans_dedup WHERE user_id=" + std::to_string(user_id) +
        " AND trans_id=" + std::to_string(trans_id) + " LIMIT 1;";
    if (!cli.QueryScalarUInt64(sel, hit)) return false;

    if (hit == 1) {
        out_acquired = false;
        return true;
    }
    return false;
}

bool TransDedupDao::GetResult(MysqlClient& cli,
    uint64_t user_id,
    uint64_t trans_id,
    std::string& out_resp_code4,
    std::string& out_resp_pkt_bytes,
    bool& out_done) {
    out_resp_code4.clear();
    out_resp_pkt_bytes.clear();
    out_done = false;

    // 读取 resp_code + HEX(resp_body)
    const std::string sql =
        "SELECT resp_code, IFNULL(HEX(resp_body),'') FROM trans_dedup "
        "WHERE user_id=" + std::to_string(user_id) +
        " AND trans_id=" + std::to_string(trans_id) +
        " LIMIT 1;";

    MysqlClient::Result res;
    if (!cli.Query(sql, res)) return false;
    if (!res.get()) return false;

    MYSQL_ROW row = mysql_fetch_row(res.get());
    if (!row) return false;

    if (row[0]) out_resp_code4.assign(row[0]);
    std::string hex_pkt;
    if (row[1]) hex_pkt.assign(row[1]);

    if (out_resp_code4 != "PEND") out_done = true;

    // 即便未 done，也把 pkt 解出来（一般为空）
    return FromHex(hex_pkt, out_resp_pkt_bytes);
}

bool TransDedupDao::UpdateResult(MysqlClient& cli,
    uint64_t user_id,
    uint64_t trans_id,
    const std::string& resp_code4,
    const std::string& resp_pkt_bytes) {
    const std::string code = cli.Escape(resp_code4);
    const std::string hex = ToHex(resp_pkt_bytes.data(), resp_pkt_bytes.size());

    const std::string upd =
        "UPDATE trans_dedup SET "
        "resp_code='" + code + "', "
        "resp_body=UNHEX('" + hex + "') "
        "WHERE user_id=" + std::to_string(user_id) +
        " AND trans_id=" + std::to_string(trans_id) + ";";

    return cli.Exec(upd);
}
