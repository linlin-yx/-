#include "dao/feature_image_dao.h"
#include <mysql/mysql.h>
#include <sstream>

static std::string Fix4Upper(const std::string& s) {
    std::string t = s;
    for (auto& c : t) if (c >= 'a' && c <= 'z') c = char(c - 'a' + 'A');
    if (t.empty()) t = "JPG";
    if (t.size() > 4) t.resize(4);
    return t;
}

bool FeatureImageDao::Insert(MysqlClient& db,
    uint64_t user_id, uint64_t video_id,
    const std::string& now_time,
    const std::string& img_fmt,
    uint32_t img_size,
    const std::string& img_path,
    const std::string& client_img_path,
    const std::string& img_sha256,
    const std::string& update_flowid) {

    const std::string t = db.Escape(now_time);
    const std::string fmt = db.Escape(Fix4Upper(img_fmt));
    const std::string path = db.Escape(img_path);
    const std::string cpath = db.Escape(client_img_path);
    const std::string sha = db.Escape(img_sha256);
    const std::string flow = db.Escape(update_flowid);

    std::ostringstream oss;
    oss << "INSERT INTO feature_images "
        << "(user_id, video_id, now_time, img_fmt, img_size, img_path, client_img_path, img_sha256, update_flowid) VALUES ("
        << user_id << ","
        << video_id << ","
        << "'" << t << "',"
        << "'" << fmt << "',"
        << img_size << ","
        << "'" << path << "',"
        << (cpath.empty() ? "NULL" : ("'" + cpath + "'")) << ","
        << (sha.empty() ? "NULL" : ("'" + sha + "'")) << ","
        << "'" << flow << "');";

    return db.Exec(oss.str());
}

bool FeatureImageDao::CountByUser(MysqlClient& db, uint64_t user_id, uint32_t& out_total) {
    out_total = 0;
    uint64_t v = 0;
    const std::string sql = "SELECT COUNT(*) FROM feature_images WHERE user_id=" + std::to_string(user_id) + ";";
    if (!db.QueryScalarUInt64(sql, v)) return false;
    out_total = (uint32_t)v;
    return true;
}

bool FeatureImageDao::ListMiniByUser(MysqlClient& db,
    uint64_t user_id, int offset, int limit,
    std::vector<FeatureImageMiniRow>& out_rows) {

    out_rows.clear();
    if (offset < 0) offset = 0;
    if (limit <= 0) limit = 10;

    std::ostringstream oss;
    oss << "SELECT update_flowid, "
        << "DATE_FORMAT(created_at,'%Y-%m-%d %H:%i:%s') AS created_at "
        << "FROM feature_images WHERE user_id=" << user_id << " "
        << "ORDER BY id DESC "
        << "LIMIT " << offset << "," << limit << ";";

    MysqlClient::Result res;
    if (!db.Query(oss.str(), res)) return false;
    if (!res.get()) return true;

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res.get())) != nullptr) {
        FeatureImageMiniRow r;
        if (row[0]) r.update_flowid = row[0];
        if (row[1]) r.created_at = row[1];
        out_rows.push_back(std::move(r));
    }
    return true;
}


static uint32_t ToU32(const char* s) {
    if (!s) return 0;
    return (uint32_t)std::strtoul(s, nullptr, 10);
}

bool FeatureImageDao::GetMetaByFlowid(MysqlClient& db,
    const std::string& update_flowid,
    FeatureImageMeta& out_meta,
    bool& found) {

    found = false;
    out_meta = FeatureImageMeta{};

    const std::string flow = db.Escape(update_flowid);
    std::ostringstream oss;
    oss << "SELECT img_size, img_fmt, img_path FROM feature_images "
        << "WHERE update_flowid='" << flow << "' LIMIT 1;";

    MysqlClient::Result res;
    if (!db.Query(oss.str(), res)) return false;
    if (!res.get()) return true;

    MYSQL_ROW row = mysql_fetch_row(res.get());
    if (!row) return true;

    found = true;
    out_meta.img_size = ToU32(row[0]);
    if (row[1]) out_meta.img_fmt = row[1];
    if (row[2]) out_meta.img_path = row[2];
    return true;
}