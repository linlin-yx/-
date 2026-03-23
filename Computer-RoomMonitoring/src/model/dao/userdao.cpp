#include "userdao.h"


#include <QDebug>

// 工具函数：从 sqlite3_get_table 的结果中取字段位置
static int columnIndex(char **table, int cols, const QString &colName)
{
    for (int c = 0; c < cols; ++c) {
        QString name = QString::fromUtf8(table[c]);
        if (name.compare(colName, Qt::CaseInsensitive) == 0)
            return c;
    }
    return -1;
}

UserDao::UserDao(QObject *parent)
    : QObject(parent)
{
    m_db=SingleDB::getInstance();

}

bool UserDao::getUserByUsername(const QString &username,
                                UserEntity &outUser,
                                QString &errMsg)
{
    if (!m_db) {
        errMsg = QStringLiteral("db is null");
        return false;
    }
    QString safeUsername = username;
    safeUsername.replace("'", "''");
    QString sql = QStringLiteral(
        "SELECT id, username, password_md5, nickname, create_time "
        "FROM t_user WHERE username = '%1' LIMIT 1"
    ).arg(safeUsername);  // 防注入，简单替换单引号

    char **qres = nullptr;
    int rows = 0, cols = 0;
    QString dbErr;

    int rc = m_db->selectSql(sql, qres, rows, cols, &dbErr);
    if (rc != SQLITE_OK) {
        errMsg = dbErr;
        if (qres) m_db->freeTable(qres);
        return false;
    }

    if (rows <= 0) {
        // 没有记录
        if (qres) m_db->freeTable(qres);
        return false;
    }

    // sqlite3_get_table 的返回布局：
    //   [0..cols-1]          -> 列名
    //   [cols..cols+cols-1]  -> 第一行数据
    int idx_id       = columnIndex(qres, cols, "id");
    int idx_username = columnIndex(qres, cols, "username");
    int idx_pwdmd5   = columnIndex(qres, cols, "password_md5");
    int idx_nickname = columnIndex(qres, cols, "nickname");
    int idx_ctime    = columnIndex(qres, cols, "create_time");

    if (idx_id < 0 || idx_username < 0 || idx_pwdmd5 < 0 ||
        idx_nickname < 0 || idx_ctime < 0) {
        errMsg = QStringLiteral("t_user 字段列名不匹配");
        m_db->freeTable(qres);
        return false;
    }

    // 第一行起始位置
    int base = cols;  // 因为前 cols 个是列名

    auto getStr = [&](int col) -> QString {
        const char *val = qres[base + col];
        return val ? QString::fromUtf8(val) : QString();
    };

    outUser.setId(getStr(idx_id).toInt());
    outUser.setUsername(getStr(idx_username));
    outUser.setPasswordMd5(getStr(idx_pwdmd5));
    outUser.setNickname(getStr(idx_nickname));
//    outUser.setCreateTimeString(getStr(idx_ctime));

    m_db->freeTable(qres);
    return true;
}

bool UserDao::existsUsername(const QString &username,
                             bool &exists,
                             QString &errMsg)
{
    exists = false;
    if (!m_db) {
        errMsg = QStringLiteral("db is null");
        return false;
    }

    QString safeUsername = username;
    safeUsername.replace("'", "''");
    QString sql = QStringLiteral(
        "SELECT COUNT(1) AS cnt FROM t_user WHERE username = '%1'"
    ).arg(safeUsername);

    char **qres = nullptr;
    int rows = 0, cols = 0;
    QString dbErr;

    int rc = m_db->selectSql(sql, qres, rows, cols, &dbErr);
    if (rc != SQLITE_OK) {
        errMsg = dbErr;
        if (qres) m_db->freeTable(qres);
        return false;
    }

    if (rows <= 0 || cols <= 0) {
        m_db->freeTable(qres);
        exists = false;
        return true;
    }

    int idx_cnt = columnIndex(qres, cols, "cnt");
    if (idx_cnt < 0) {
        m_db->freeTable(qres);
        errMsg = QStringLiteral("COUNT 结果列名不匹配");
        return false;
    }

    int base = cols;
    const char *val = qres[base + idx_cnt];
    int cnt = val ? QByteArray(val).toInt() : 0;
    exists = (cnt > 0);

    m_db->freeTable(qres);
    return true;
}

bool UserDao::createUser(UserEntity &user,
                         QString &errMsg)
{
    if (!m_db) {
        errMsg = QStringLiteral("db is null");
        return false;
    }

    qDebug() << user.username() << ";" << user.passwordMd5() << ";" << user.nickname();

    // 1. 生成当前时间，作为 create_time 写入数据库
    QDateTime now = QDateTime::currentDateTime();
    QString createTimeStr = now.toString("yyyy-MM-dd HH:mm:ss");

    // 如果 UserEntity 里有 createTime 字段，可以顺便写回去（可选）
    // user.setCreateTime(now);

    // 2. 简单转义单引号，避免破坏 SQL 语法
    QString usernameEsc = user.username();
    usernameEsc.replace("'", "''");

    QString passwordEsc = user.passwordMd5();
    passwordEsc.replace("'", "''");

    QString nicknameEsc = user.nickname();
    nicknameEsc.replace("'", "''");

    QString createTimeEsc = createTimeStr;
    createTimeEsc.replace("'", "''");

    // 3. 显式插入 create_time 字段，不再依赖数据库默认值
    QString sql = QStringLiteral(
        "INSERT INTO t_user (username, password_md5, nickname, create_time) "
        "VALUES ('%1', '%2', '%3', '%4')"
    )
    .arg(usernameEsc)
    .arg(passwordEsc)
    .arg(nicknameEsc)
    .arg(createTimeEsc);

    qDebug() << "[UserDao] sql =" << sql;

    // 4. 执行 SQL
    QString dbErr;
    int rc = m_db->execSql(sql, &dbErr);
    if (rc != SQLITE_OK) {
        errMsg = dbErr;
        qDebug() << "[UserDao] execSql rc =" << rc << " err =" << dbErr;
        return false;
    }

    return true;
}

