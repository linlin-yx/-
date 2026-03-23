#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "db/mysql_client.h"

/*
 * VideoDao：videos 表相关 SQL 封装
 *
 * 表：videos
 * - UNIQUE KEY uk_user_vpath(user_id, video_path)
 *
 * 约定：
 * - UpsertMeta：按 (user_id, video_path) 幂等写入/更新，返回 video_id
 * - ListByUser：按 user_id 分页返回列表（created_at DESC）
 */

struct VideoRow {
    uint64_t id = 0;
    std::string video_name;
    std::string video_path;
    std::string cover_path;
    std::string cover_fmt;
};

class VideoDao {
public:
    static bool UpsertMeta(MysqlClient& db,
        uint64_t user_id,
        const std::string& video_name,
        const std::string& video_path,
        const std::string& cover_path,
        const std::string& cover_fmt,
        const std::string& client_ip,
        uint64_t& out_video_id);

    static bool ListByUser(MysqlClient& db,
        uint64_t user_id,
        int offset,
        int limit,
        std::vector<VideoRow>& out_rows);

    static bool DeleteByUserVideo(MysqlClient& db,
        uint64_t user_id,
        uint64_t video_id,
        bool& out_existed);   // existed=true 表示删之前存在；false 表示本来就不存在（幂等成功）

};
