#include "dao/play_record_dao.h"

#include <mysql/mysql.h>
#include <cstdlib>
#include <sstream>

static std::string SafeTimeOrNow(const std::string& t19) {
    // 若为空，SQL 使用 NOW()
    return t19;
}

bool PlayRecordDao::Upsert(MysqlClient& db,
    uint64_t user_id,
    uint64_t video_id,
    const std::string& video_name,
    int seek_sec,
    int duration_sec,
    const std::string& play_time_19,
    const std::string& location,
    const std::string& update_flowid,
    uint32_t trans_id) {

    const std::string vname = db.Escape(video_name);
    const std::string loc = db.Escape(location);
    const std::string flow = db.Escape(update_flowid);

    std::ostringstream oss;
    oss << "INSERT INTO play_records "
        << "(user_id, video_id, video_name, seek_sec, duration_sec, last_play_at, location, update_flowid, last_trans_id) VALUES ("
        << user_id << ","
        << video_id << ","
        << (vname.empty() ? "NULL" : ("'" + vname + "'")) << ","
        << seek_sec << ","
        << duration_sec << ",";

    if (play_time_19.empty()) {
        oss << "NOW(),";
    }
    else {
        const std::string t = db.Escape(SafeTimeOrNow(play_time_19));
        oss << "'" << t << "',";
    }

    oss << (loc.empty() ? "NULL" : ("'" + loc + "'")) << ","
        << "'" << flow << "',"
        << trans_id
        << ") "
        << "ON DUPLICATE KEY UPDATE "
        << "video_name=VALUES(video_name),"
        << "seek_sec=VALUES(seek_sec),"
        << "duration_sec=VALUES(duration_sec),"
        << "last_play_at=VALUES(last_play_at),"
        << "location=VALUES(location),"
        << "update_flowid=VALUES(update_flowid),"
        << "last_trans_id=VALUES(last_trans_id);";

    return db.Exec(oss.str());
}

bool PlayRecordDao::Get(MysqlClient& db,
    uint64_t user_id,
    uint64_t video_id,
    bool& out_found,
    PlayRecordRow& out_row) {

    out_found = false;
    out_row = PlayRecordRow{};
    out_row.user_id = user_id;
    out_row.video_id = video_id;

    std::ostringstream oss;
    oss << "SELECT seek_sec, duration_sec, update_flowid "
        << "FROM play_records WHERE user_id=" << user_id
        << " AND video_id=" << video_id
        << " LIMIT 1;";

    MysqlClient::Result res;
    if (!db.Query(oss.str(), res)) return false;
    if (!res.get()) return true;

    MYSQL_ROW row = mysql_fetch_row(res.get());
    if (!row) return true;

    out_found = true;
    if (row[0]) out_row.seek_sec = std::atoi(row[0]);
    if (row[1]) out_row.duration_sec = std::atoi(row[1]);
    if (row[2]) out_row.update_flowid = row[2];
    return true;
}
