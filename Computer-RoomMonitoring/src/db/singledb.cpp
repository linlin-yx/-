#include "singledb.h"
#include <QByteArray>

SingleDB* SingleDB::s_instance = nullptr;
SingleDB::GC SingleDB::GC::gc;

SingleDB* SingleDB::getInstance() noexcept
{
    // 简单序列化创建过程，避免极端并发下重复 new
    static QMutex createMtx;
    QMutexLocker lk(&createMtx);
    if (s_instance == nullptr) {
        s_instance = new SingleDB();
//        qDebug() << "[SingleDB] first create";
    } else {
//        qDebug() << "[SingleDB] duplicated create";
    }
    return s_instance;
}

SingleDB::SingleDB() = default;

SingleDB::~SingleDB()
{
    if (db_) {
        sqlite3_close(db_);
        db_ = nullptr;
        qDebug() << "[SingleDB] db closed";
    }
}

bool SingleDB::open(const QString& dbFile)
{
    QMutexLocker lk(&mtx_);
    if (db_) {
        return true;
    }

    const QByteArray path = dbFile.toUtf8();
    const int flags = SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX;
    int rc = sqlite3_open_v2(path.constData(), &db_, flags, nullptr);
    if (rc != SQLITE_OK) {
        qDebug() << "[SingleDB] open failed:" << (db_ ? sqlite3_errmsg(db_) : "no handle");
        if (db_) { sqlite3_close(db_); db_ = nullptr; }
        return false;
    }

    // 连接级 PRAGMA
    applyPragmas();
    qDebug() << "[SingleDB] OPEN DATABASE SUCCESS:" << dbFile;
    return true;
}

void SingleDB::applyPragmas() noexcept
{
    if (!db_) return;
    // 等待锁超时（毫秒）
    sqlite3_busy_timeout(db_, 8000);
    // 外键约束
    sqlite3_exec(db_, "PRAGMA foreign_keys=ON;", nullptr, nullptr, nullptr);
    // WAL 并发更好
    sqlite3_exec(db_, "PRAGMA journal_mode=WAL;", nullptr, nullptr, nullptr);
    // 同步级别（性能/可靠性折中）
    sqlite3_exec(db_, "PRAGMA synchronous=NORMAL;", nullptr, nullptr, nullptr);
}

int SingleDB::execSql(const QString& sql, QString* outErr)
{
    QMutexLocker lk(&mtx_);
    if (!db_) {
        if(outErr) *outErr = "db not opened";
        return SQLITE_ERROR;
    }
//    qDebug() << "[SingleDB] execSql:" << sql;
    char* err = nullptr;
//    const QByteArray u8 = sql.toUtf8();
    int rc = sqlite3_exec(db_, sql.toUtf8(), nullptr, nullptr, &err);
//    qDebug()<<"[SingleDB] sql="<<rc;
    if (rc != SQLITE_OK) {
        if (outErr) *outErr = err ? QString::fromUtf8(err) : QStringLiteral("exec failed");
        qDebug() << "[SingleDB] exec error:" << (err ? err : "unknown");
        if (err) sqlite3_free(err);
    }
    return rc;
}




int SingleDB::selectSql(const QString& sql, char**& qres, int& rows, int& cols,
                        QString* outErr)
{
    QMutexLocker lk(&mtx_);
    if (!db_) { if(outErr) *outErr = "db not opened";
        return SQLITE_ERROR;
    }

    char* err = nullptr;
    const QByteArray u8 = sql.toUtf8();
    // 注意：rows 为数据行数（不含表头），qres 的第一行是列名
//    qDebug()<<"[SingleDB] sql="<<u8;
//    qDebug()<<"[SingleDB] db_="<<db_;
    int rc = sqlite3_get_table(db_, u8.constData(), &qres, &rows, &cols, &err);
    if (rc != SQLITE_OK) {
        if (outErr) *outErr = err ? QString::fromUtf8(err) : QStringLiteral("select failed");
        qDebug() << "[SingleDB] select error:" << (err ? err : "unknown");
        if (err) sqlite3_free(err);
    }
//    qDebug()<<"[SingleDB] sql="<<rc;
    return rc;
}

void SingleDB::freeTable(char** table) noexcept
{

    if (table)
    {
        sqlite3_free_table(table);
//        qDebug() << "[SingleDB] freeTable called" << table;
    }

}

