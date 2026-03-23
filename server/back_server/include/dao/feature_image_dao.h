#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "db/mysql_client.h"

struct FeatureImageMiniRow {
    std::string created_at;     // 19
    std::string update_flowid;  // 23
};

struct FeatureImageMeta {
    uint32_t img_size = 0;   // bytes
    std::string img_fmt;     // "JPG"/"PNG"
    std::string img_path;    // 保存路径
};


class FeatureImageDao {
public:
    static bool Insert(MysqlClient& db,
        uint64_t user_id,
        uint64_t video_id,
        const std::string& now_time,
        const std::string& img_fmt,
        uint32_t img_size,
        const std::string& img_path,
        const std::string& client_img_path,
        const std::string& img_sha256,
        const std::string& update_flowid);

    static bool CountByUser(MysqlClient& db,
        uint64_t user_id,
        uint32_t& out_total);

    static bool ListMiniByUser(MysqlClient& db,
        uint64_t user_id,
        int offset,
        int limit,
        std::vector<FeatureImageMiniRow>& out_rows);

    static bool GetMetaByFlowid(MysqlClient& db,
        const std::string& update_flowid,
        FeatureImageMeta& out_meta,
        bool& found);
};