#include "dao/user_dao.h"

bool UserDao::VerifyLogin(MysqlClient& cli,
    const std::string& username,
    const std::string& pwd_md5,
    uint64_t& out_user_id) {
    out_user_id = 0;

    const std::string u = cli.Escape(username);
    const std::string p = cli.Escape(pwd_md5);

    // 只认 status=1 为有效账号
    const std::string sql =
        "SELECT id FROM users "
        "WHERE username='" + u + "' AND pwd_md5='" + p + "' AND status=1 "
        "LIMIT 1;";

    // QueryScalar：无行 => out_user_id 仍为 0（返回 true）
    return cli.QueryScalarUInt64(sql, out_user_id);
}

bool UserDao::UpdateLastLogin(MysqlClient& cli,
    uint64_t user_id,
    const std::string& client_ip) {
    const std::string ip = cli.Escape(client_ip.empty() ? "0.0.0.0" : client_ip);

    const std::string sql =
        "UPDATE users SET last_login_at=NOW(), last_login_ip='" + ip + "' "
        "WHERE id=" + std::to_string(user_id) + ";";

    return cli.Exec(sql);
}
