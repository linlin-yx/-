#pragma once
#include <cstdint>
#include <string>

#include "db/mysql_client.h"

/*
 * PlayRecordDao：play_records 表 SQL 封装
 * - Upsert：2010 上传播放记录（插入或更新）
 * - Get：2002 获取播放记录（不存在也算成功，返回0）
 */
struct PlayRecordRow {
    uint64_t user_id = 0;
    uint64_t video_id = 0;
    int seek_sec = 0;
    int duration_sec = 0;
    std::string update_flowid; // 23
};

class PlayRecordDao {
public:
    // upsert 播放记录（uk_user_video 保证唯一）
    static bool Upsert(MysqlClient& db,
        uint64_t user_id,
        uint64_t video_id,
        const std::string& video_name,
        int seek_sec,
        int duration_sec,
        const std::string& play_time_19,   // "YYYY-MM-DD HH:MM:SS"
        const std::string& location,
        const std::string& update_flowid,  // 23
        uint32_t trans_id);

    // 获取播放记录：不存在返回 true 且 out.found=false
    static bool Get(MysqlClient& db,
        uint64_t user_id,
        uint64_t video_id,
        bool& out_found,
        PlayRecordRow& out_row);
};
