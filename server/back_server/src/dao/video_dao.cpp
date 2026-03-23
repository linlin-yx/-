#include "dao/video_dao.h"

#include <mysql/mysql.h>

#include <cstdlib>
#include <sstream>

static std::string Fix4(const std::string& s) {
    // cover_fmt 裁剪到 <=4 字节（避免写入 '\0'）
    if (s.empty()) return "JPG";
    if (s.size() <= 4) return s;
    return s.substr(0, 4);
}

bool VideoDao::UpsertMeta(MysqlClient& db,
    uint64_t user_id,
    const std::string& video_name,
    const std::string& video_path,
    const std::string& cover_path,
    const std::string& cover_fmt,
    const std::string& client_ip,
    uint64_t& out_video_id) {

    out_video_id = 0;

    const std::string name = db.Escape(video_name);
    const std::string vpath = db.Escape(video_path);
    const std::string cpath = db.Escape(cover_path);
    const std::string fmt = db.Escape(Fix4(cover_fmt));
    const std::string ip = db.Escape(client_ip.empty() ? "0.0.0.0" : client_ip);

    // uk_user_vpath(user_id, video_path) 做幂等
    // id=LAST_INSERT_ID(id) 让 SELECT LAST_INSERT_ID() 同样返回旧 id
    std::ostringstream oss;
    oss << "INSERT INTO videos (user_id, video_name, video_path, cover_path, cover_fmt, last_upload_ip) VALUES ("
        << user_id << ","
        << "'" << name << "',"
        << "'" << vpath << "',"
        << "'" << cpath << "',"
        << "'" << fmt << "',"
        << "'" << ip << "') "
        << "ON DUPLICATE KEY UPDATE "
        << "video_name=VALUES(video_name),"
        << "cover_path=VALUES(cover_path),"
        << "cover_fmt=VALUES(cover_fmt),"
        << "last_upload_ip=VALUES(last_upload_ip),"
        << "id=LAST_INSERT_ID(id);";

    if (!db.Exec(oss.str())) return false;

    return db.QueryScalarUInt64("SELECT LAST_INSERT_ID();", out_video_id);
}

bool VideoDao::ListByUser(MysqlClient& db,
    uint64_t user_id,
    int offset,
    int limit,
    std::vector<VideoRow>& out_rows) {

    out_rows.clear();
    if (offset < 0) offset = 0;
    if (limit <= 0) limit = 10;

    std::ostringstream oss;
    oss << "SELECT id, video_name, video_path, cover_path, cover_fmt "
        << "FROM videos WHERE user_id=" << user_id << " "
        << "ORDER BY created_at DESC "
        << "LIMIT " << offset << "," << limit << ";";

    MysqlClient::Result res;
    if (!db.Query(oss.str(), res)) return false;
    if (!res.get()) return true;

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res.get())) != nullptr) {
        VideoRow r;
        if (row[0]) r.id = static_cast<uint64_t>(std::strtoull(row[0], nullptr, 10));
        if (row[1]) r.video_name = row[1];
        if (row[2]) r.video_path = row[2];
        if (row[3]) r.cover_path = row[3];
        if (row[4]) r.cover_fmt = row[4];
        out_rows.push_back(std::move(r));
    }
    return true;
}

bool VideoDao::DeleteByUserVideo(MysqlClient& db,
    uint64_t user_id,
    uint64_t video_id,
    bool& out_existed) {

    out_existed = false;

    // 1) 先判断是否存在（避免 MysqlClient 没有 affected_rows）
    uint64_t found = 0;
    {
        std::string sql = "SELECT id FROM videos WHERE id=" + std::to_string(video_id) +
            " AND user_id=" + std::to_string(user_id) + " LIMIT 1;";
        if (!db.QueryScalarUInt64(sql, found)) return false;
    }

    if (found == 0) {
        // 不存在：幂等成功
        out_existed = false;
        return true;
    }
    out_existed = true;

    // 2) 删除播放记录（确保“级联删除效果”）
    // 注意：如果你的表名不是 play_records，请把下面 SQL 的表名改成你真实表名
    {
        std::string sql = "DELETE FROM play_records WHERE user_id=" + std::to_string(user_id) +
            " AND video_id=" + std::to_string(video_id) + ";";
        if (!db.Exec(sql)) return false;
    }

    // 3) 删除视频
    {
        std::string sql = "DELETE FROM videos WHERE id=" + std::to_string(video_id) +
            " AND user_id=" + std::to_string(user_id) + " LIMIT 1;";
        if (!db.Exec(sql)) return false;
    }

    return true;
}
