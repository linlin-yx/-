#include "dao/sms_code_dao.h"

#include <sstream>

static std::string FixScene4(const std::string& scene) {
    if (scene.size() == 4) return scene;
    if (scene.empty()) return "1002";
    if (scene.size() > 4) return scene.substr(0, 4);
    std::string s = scene;
    while (s.size() < 4) s.push_back('0');
    return s;
}

bool SmsCodeDao::CanSendNow(MysqlClient& db,
    const std::string& mobile,
    const std::string& scene_in,
    int min_interval_sec,
    int& retry_after_sec) {

    retry_after_sec = 0;
    if (min_interval_sec <= 0) return true;

    const std::string m = db.Escape(mobile);
    const std::string scene = db.Escape(FixScene4(scene_in));

    // 若无记录，允许发送（QueryScalar 无行返回 out=0，仍 true）
    uint64_t diff = 0;
    std::ostringstream oss;
    oss << "SELECT IFNULL(MAX(TIMESTAMPDIFF(SECOND, last_send_at, NOW())), 999999) "
        << "FROM sms_codes WHERE mobile='" << m << "' AND scene='" << scene << "';";
    if (!db.QueryScalarUInt64(oss.str(), diff)) return false;

    if ((int)diff >= min_interval_sec) {
        retry_after_sec = 0;
        return true;
    }

    retry_after_sec = min_interval_sec - (int)diff;
    if (retry_after_sec < 1) retry_after_sec = 1;
    return true;
}

bool SmsCodeDao::UpsertNewCode(MysqlClient& db,
    const std::string& mobile,
    const std::string& scene_in,
    const std::string& code6,
    int expire_sec) {

    const std::string m = db.Escape(mobile);
    const std::string scene = db.Escape(FixScene4(scene_in));
    const std::string c = db.Escape(code6);

    if (expire_sec <= 0) expire_sec = 300;

    std::ostringstream oss;
    oss << "INSERT INTO sms_codes (mobile, scene, code, status, send_cnt, last_send_at, expires_at) VALUES ("
        << "'" << m << "',"
        << "'" << scene << "',"
        << "'" << c << "',"
        << "0,"
        << "1,"
        << "NOW(),"
        << "DATE_ADD(NOW(), INTERVAL " << expire_sec << " SECOND)"
        << ") "
        << "ON DUPLICATE KEY UPDATE "
        << "code=VALUES(code),"
        << "status=0,"
        << "send_cnt=send_cnt+1,"
        << "last_send_at=NOW(),"
        << "expires_at=VALUES(expires_at),"
        << "used_at=NULL;";

    return db.Exec(oss.str());
}

bool SmsCodeDao::VerifyAndConsume(MysqlClient& db,
    const std::string& mobile,
    const std::string& scene_in,
    const std::string& code6,
    bool& out_ok) {

    out_ok = false;

    const std::string m = db.Escape(mobile);
    const std::string scene = db.Escape(FixScene4(scene_in));
    const std::string c = db.Escape(code6);

    // 原子消费：status=0 且未过期 且 code 匹配
    std::ostringstream oss;
    oss << "UPDATE sms_codes SET status=1, used_at=NOW() "
        << "WHERE mobile='" << m << "' AND scene='" << scene << "' "
        << "AND status=0 AND expires_at>NOW() AND code='" << c << "' "
        << "LIMIT 1;";

    if (!db.Exec(oss.str())) return false;

    uint64_t rc = 0;
    if (!db.QueryScalarUInt64("SELECT ROW_COUNT();", rc)) return false;

    out_ok = (rc == 1);
    return true;
}
