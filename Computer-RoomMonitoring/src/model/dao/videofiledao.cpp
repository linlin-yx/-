#include "model/dao/videofiledao.h"
#include <QDebug>

VideoFileDao::VideoFileDao()
    : m_db(SingleDB::getInstance())
{}

bool VideoFileDao::insert(const VideoFileEntity &entity, QString *outError)
{
    if (!m_db) {
        if (outError) *outError = QStringLiteral("database instance is null");
        return false;
    }

    // 1. 取字段
    const QString path    = entity.getFilePath();
    QDateTime     start   = entity.getStartTime();
    QDateTime     end     = entity.getEndTime();
    qint64        durSec  = entity.getDurationSec();
    qint64        sizeB   = entity.getFileSizeBytes();
    int           devId   = entity.getDeviceId();
    QDateTime     create  = entity.getCreateTime();

    if (path.isEmpty()) {
        if (outError) *outError = QStringLiteral("file path is empty");
        return false;
    }
    if (!start.isValid()) {
        start = QDateTime::currentDateTime();
    }
    if (!create.isValid()) {
        create = QDateTime::currentDateTime();
    }

    const QString pathEsc   = escapeSqlString(path);
    const QString startStr  = start.toString("yyyy-MM-dd HH:mm:ss");
    const QString startEsc  = escapeSqlString(startStr);

    QString endStr;
    QString endEsc;
    if (end.isValid()) {
        endStr = end.toString("yyyy-MM-dd HH:mm:ss");
        endEsc = escapeSqlString(endStr);
    }

    const QString createStr = create.toString("yyyy-MM-dd HH:mm:ss");
    const QString createEsc = escapeSqlString(createStr);

    // device_id 允许为 NULL
    QString devIdSql = (devId > 0) ? QString::number(devId) : "NULL";

    // duration_sec / file_size_bytes 允许为 NULL
    QString durSql  = (durSec  >= 0) ? QString::number(durSec)  : "NULL";
    QString sizeSql = (sizeB   >= 0) ? QString::number(sizeB)   : "NULL";

    QString endSql;
    if (!endEsc.isEmpty()) {
        endSql = QString("'%1'").arg(endEsc);
    } else {
        endSql = "NULL";
    }

    // 2. 拼 SQL：对应 schema.sql 里的 t_video_file
    QString sql = QStringLiteral(
        "INSERT INTO t_video_file "
        "(file_path, start_time, end_time, duration_sec, file_size_bytes, device_id, create_time) "
        "VALUES ('%1', '%2', %3, %4, %5, %6, '%7')"
    ).arg(
        pathEsc,
        startEsc,
        endSql,
        durSql,
        sizeSql,
        devIdSql,
        createEsc
    );

    // 3. 执行
    QString err;
    int rc = m_db->execSql(sql, &err);
    if (rc != SQLITE_OK) {
        if (outError) *outError = err;
        qDebug() << "[VideoFileDao] insert failed:" << err;
        return false;
    }

    return true;
}

QString VideoFileDao::escapeSqlString(const QString &s) const
{
    QString res = s;
    res.replace("'", "''");
    return res;
}



bool VideoFileDao::queryByDate(const QDate &date,
                               int page,
                               int pageSize,
                               QVector<VideoFileEntity> &outList,
                               int &outTotalCount,
                               QString *outError)
{
    outList.clear();
    outTotalCount = 0;

    if (!m_db) {
        if (outError) *outError = QStringLiteral("database instance is null");
        return false;
    }
    if (!date.isValid()) {
        if (outError) *outError = QStringLiteral("date is invalid");
        return false;
    }
    if (page <= 0)     page     = 1;
    if (pageSize <= 0) pageSize = 10;

    // 时间范围：[date 00:00:00, nextDay 00:00:00)
    QString beginStr = date.toString("yyyy-MM-dd") + " 00:00:00";
    QString endStr   = date.addDays(1).toString("yyyy-MM-dd") + " 00:00:00";

    QString beginEsc = escapeSqlString(beginStr);
    QString endEsc   = escapeSqlString(endStr);

    // 1) 先查总条数
    QString countSql = QStringLiteral(
        "SELECT COUNT(*) FROM t_video_file "
        "WHERE start_time >= '%1' AND start_time < '%2'"
    ).arg(beginEsc, endEsc);

    char **table = nullptr;
    int rows = 0, cols = 0;
    QString err;

    int rc = m_db->selectSql(countSql, table, rows, cols, &err);
    if (rc != SQLITE_OK) {
        if (outError) *outError = err;
        qDebug() << "[VideoFileDao] count by date failed:" << err;
        if (table) m_db->freeTable(table);
        return false;
    }

    if (rows > 0 && cols > 0) {
        // sqlite3_get_table 风格：第 0~cols-1 是列名，数据从 idx=cols 开始
        QString sCount = QString::fromUtf8(table[cols] ? table[cols] : "");
        bool ok = false;
        outTotalCount = sCount.toInt(&ok);
        if (!ok) outTotalCount = 0;
    }
    if (table) {
        m_db->freeTable(table);
        table = nullptr;
    }

    if (outTotalCount == 0) {
        // 没有数据不算错误
        return true;
    }

    // 2) 查询当前页数据
    int offset = (page - 1) * pageSize;
    if (offset < 0) offset = 0;

    QString selectSql = QStringLiteral(
        "SELECT id, file_path, start_time, end_time, duration_sec, "
        "       file_size_bytes, device_id, create_time "
        "FROM t_video_file "
        "WHERE start_time >= '%1' AND start_time < '%2' "
        "ORDER BY start_time DESC "
        "LIMIT %3 OFFSET %4"
    ).arg(beginEsc, endEsc)
     .arg(pageSize)
     .arg(offset);

    rc = m_db->selectSql(selectSql, table, rows, cols, &err);
    if (rc != SQLITE_OK) {
        if (outError) *outError = err;
        qDebug() << "[VideoFileDao] select by date failed:" << err;
        if (table) m_db->freeTable(table);
        return false;
    }

    if (rows <= 0 || cols <= 0) {
        if (table) m_db->freeTable(table);
        return true;
    }

    // 列顺序一定要和 SELECT 对齐
    // 0: id
    // 1: file_path
    // 2: start_time
    // 3: end_time
    // 4: duration_sec
    // 5: file_size_bytes
    // 6: device_id
    // 7: create_time

    for (int r = 0; r < rows; ++r) {
        int base = cols * (r + 1); // 跳过表头

        auto getCol = [&](int c) -> QString {
            char *p = table[base + c];
            return p ? QString::fromUtf8(p) : QString();
        };

        VideoFileEntity e;

        // id
        bool ok = false;
        int id = getCol(0).toInt(&ok);
        if (ok) e.setId(id);

        // file_path
        e.setFilePath(getCol(1));

        // start_time
        QString startStr = getCol(2);
        if (!startStr.isEmpty()) {
            QDateTime dt = QDateTime::fromString(startStr, "yyyy-MM-dd HH:mm:ss");
            dt.setTimeSpec(Qt::LocalTime);
            e.setStartTime(dt);
        }

        // end_time
        QString endStr2 = getCol(3);
        if (!endStr2.isEmpty()) {
            QDateTime dt = QDateTime::fromString(endStr2, "yyyy-MM-dd HH:mm:ss");
            dt.setTimeSpec(Qt::LocalTime);
            e.setEndTime(dt);
        }

        // duration_sec
        if (!getCol(4).isEmpty()) {
            qint64 dur = getCol(4).toLongLong(&ok);
            if (ok) e.setDurationSec(dur);
        }

        // file_size_bytes
        if (!getCol(5).isEmpty()) {
            qint64 size = getCol(5).toLongLong(&ok);
            if (ok) e.setFileSizeBytes(size);
        }

        // device_id
        if (!getCol(6).isEmpty()) {
            int devId = getCol(6).toInt(&ok);
            if (ok) e.setDeviceId(devId);
        }

        // create_time
        QString createStr = getCol(7);
        if (!createStr.isEmpty()) {
            QDateTime dt = QDateTime::fromString(createStr, "yyyy-MM-dd HH:mm:ss");
            dt.setTimeSpec(Qt::LocalTime);
            e.setCreateTime(dt);
        }

        outList.push_back(e);
    }

    if (table) {
        m_db->freeTable(table);
        table = nullptr;
    }

    return true;
}


bool VideoFileDao::deleteById(int id, QString *outError)
{
    if (!m_db) {
        if (outError) *outError = QStringLiteral("database instance is null");
        return false;
    }
    if (id <= 0) {
        if (outError) *outError = QStringLiteral("invalid id");
        return false;
    }

    QString sql = QStringLiteral(
        "DELETE FROM t_video_file WHERE id=%1"
    ).arg(id);

    QString err;
    int rc = m_db->execSql(sql, &err);
    if (rc != SQLITE_OK) {
        if (outError) *outError = err;
        qDebug() << "[VideoFileDao] deleteById failed:" << err;
        return false;
    }
    return true;
}
