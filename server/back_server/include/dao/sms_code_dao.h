#pragma once
#include <cstdint>
#include <string>

#include "db/mysql_client.h"

/*
 * sms_codes 表 DAO
 *
 * 依赖表结构（建议）：
 *  mobile VARCHAR(20), scene CHAR(4), code CHAR(6),
 *  status TINYINT(0未用/1已用), send_cnt, last_send_at, expires_at, used_at
 *  UNIQUE KEY uk_mobile_scene (mobile, scene)
 *
 * 主要能力：
 *  - CanSendNow: 频控查询（返回 retry_after_sec）
 *  - UpsertNewCode: 写入/更新验证码记录（刷新 expires_at、last_send_at、send_cnt）
 *  - VerifyAndConsume: 校验验证码并原子消费（UPDATE + ROW_COUNT）
 */
class SmsCodeDao {
public:
    // 频控：若允许发送返回 true 且 retry_after_sec=0；不允许返回 false 且 retry_after_sec>0
    static bool CanSendNow(MysqlClient& db,
        const std::string& mobile,
        const std::string& scene,
        int min_interval_sec,
        int& retry_after_sec);

    // 写入/更新验证码（会覆盖旧 code，刷新 expires_at，send_cnt+1）
    static bool UpsertNewCode(MysqlClient& db,
        const std::string& mobile,
        const std::string& scene,
        const std::string& code6,
        int expire_sec);

    // 校验并消费（一次性使用）
    // 成功消费 => true
    // 验证码不匹配/过期/已用 => false（不是 DB 错）
    static bool VerifyAndConsume(MysqlClient& db,
        const std::string& mobile,
        const std::string& scene,
        const std::string& code6,
        bool& out_ok);
};
