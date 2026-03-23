#pragma once
#include <cstdint>
#include <string>

#include "db/mysql_client.h"

/*
 * UserDao：用户表相关 SQL 封装
 * 约定：
 * - VerifyLogin：只负责校验用户是否存在（status=1）
 * - UpdateLastLogin：更新 last_login_at / last_login_ip
 */
class UserDao {
public:
    // 校验登录：存在则 out_user_id>0，不存在 out_user_id=0
    // 返回值表示 SQL 是否执行成功（失败通常是 DB 错）
    static bool VerifyLogin(MysqlClient& cli,
        const std::string& username,
        const std::string& pwd_md5,
        uint64_t& out_user_id);

    // 更新最后登录时间/IP；返回值表示 SQL 是否执行成功
    static bool UpdateLastLogin(MysqlClient& cli,
        uint64_t user_id,
        const std::string& client_ip);
};
