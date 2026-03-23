#ifndef SINGLEDB_H
#define SINGLEDB_H

#include "sqlite3.h"
#include <QMutex>
#include <QDebug>
#include <QString>

class SingleDB final
{
public:
    // 单例入口
    static SingleDB* getInstance() noexcept;

    // 显式打开数据库
    // 返回 true/false；失败时打印错误日志
    bool open(const QString& dbFile);

    /**
     * @brief execSql 非查询语句（建表/插入/更新/删除）
     * @param sql sql语句 [in]
     * @param outErr 可选错误文本 [out]
     * @return 返回SQLITE_OK=0 表示成功
     */
    int execSql(const QString& sql, QString* outErr = nullptr);

    /**
     * @brief selectSql 查询语句返回
     * @param sql sql语句 [in]
     * @param qres 结果表 [out]
     * @param rows 行数 [out]
     * @param cols  列数 [out]
     * @param outErr 可选错误文本 [out]
     * @return 返回SQLITE_OK=0 表示成功
     */
    int selectSql(const QString& sql, char**& qres, int& rows, int& cols,
                  QString* outErr = nullptr);

    // 释放 selectSql 的 qres（等价 sqlite3_free_table）
    void freeTable(char** table) noexcept;

private:
    SingleDB();                      // 私有构造
    ~SingleDB();                     // 负责关闭数据库
    Q_DISABLE_COPY(SingleDB)         // 禁止拷贝/赋值

    static SingleDB* s_instance;     // 单例指针（静态成员）
    sqlite3* db_ = nullptr;          // 数据库句柄
    QMutex   mtx_;                   // 线程内操作互斥

    // 连接级 PRAGMA 统一设置
    void applyPragmas() noexcept;

    // GC 机制（进程退出自动 delete 单例）
    class GC {
    public:
        ~GC() {
            if (s_instance != nullptr) {
                qDebug() << "[SingleDB] destroying singleton";
                delete s_instance;
                s_instance = nullptr;
            }
        }
        static GC gc;
    };
};

#endif // SINGLEDB_H
