#include "dao/biz_log_dao.h"

#include <sstream>

static std::string Fix4(const std::string& s) {
    // 统一裁剪/补齐到 4 字节
    std::string out = "0000";
    for (size_t i = 0; i < 4 && i < s.size(); ++i) out[i] = s[i];
    return out;
}

static std::string Clip255(const std::string& s) {
    if (s.size() <= 255) return s;
    return s.substr(0, 255);
}

bool BizLogDao::Insert(MysqlClient& db,
    bool has_user_id, uint64_t user_id,
    bool has_trans_id, uint32_t trans_id,
    const std::string& func_id,
    int direction,
    const std::string& result_code,
    bool has_cost_ms, int cost_ms,
    const std::string& remark) {

    const std::string f4 = func_id.empty() ? std::string() : Fix4(func_id);
    const std::string rc4 = Fix4(result_code);

    const std::string remark_clip = Clip255(remark);
    const std::string remark_esc = db.Escape(remark_clip);

    std::ostringstream oss;
    oss << "INSERT INTO biz_logs (user_id, trans_id, func_id, direction, result_code, cost_ms, remark) VALUES (";

    if (has_user_id) oss << user_id; else oss << "NULL";
    oss << ",";

    if (has_trans_id) oss << trans_id; else oss << "NULL";
    oss << ",";

    if (!f4.empty()) oss << "'" << f4 << "'"; else oss << "NULL";
    oss << ",";

    oss << direction << ",";
    oss << "'" << rc4 << "',";

    if (has_cost_ms) oss << cost_ms; else oss << "NULL";
    oss << ",";

    oss << "'" << remark_esc << "'";
    oss << ");";

    return db.Exec(oss.str());
}
