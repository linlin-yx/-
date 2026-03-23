#include "model/dao/alarmdao.h"
#include <QDebug>

AlarmDao::AlarmDao()
    : m_db(SingleDB::getInstance())
{
}
//
QString AlarmDao::escape(const QString &s) const
{
    QString r = s;
    r.replace("'", "''");
    return r;
}

bool AlarmDao::insert(const AlarmEntity &e, QString *outError)
{
    if (!m_db) {
        if (outError) *outError = QStringLiteral("database instance is null");
        return false;
    }

    QString msgEsc = escape(e.getMessage());

    QString alarmTimeStr  = e.getAlarmTime().toString("yyyy-MM-dd HH:mm:ss");
    QString createTimeStr = e.getCreateTime().toString("yyyy-MM-dd HH:mm:ss");

    QString alarmTimeEsc  = escape(alarmTimeStr);
    QString createTimeEsc = escape(createTimeStr);

    // 这里先不关联 sensor_id（设为 NULL），后续如果要扩展 SingleDB 支持 last_insert_rowid 再补
    int  deviceId   = e.getDeviceId();
    int  alarmType  = e.getAlarmType();
    int  alarmLevel = e.getAlarmLevel();
    double value    = e.getValue();
    double th       = e.getThreshold();

    QString sql = QStringLiteral(
        "INSERT INTO t_alarm "
        "(sensor_id, device_id, alarm_type, alarm_level, value, threshold, "
        " alarm_time, message, create_time) "
        "VALUES (NULL, %1, %2, %3, %4, %5, '%6', '%7', '%8')"
    ).arg(QString::number(deviceId),
          QString::number(alarmType),
          QString::number(alarmLevel),
          QString::number(value, 'f', 2),
          QString::number(th,    'f', 2),
          alarmTimeEsc,
          msgEsc,
          createTimeEsc);

    QString dbErr;
    int rc = m_db->execSql(sql, &dbErr);
    if (rc != SQLITE_OK) {
        if (outError) *outError = dbErr;
        qDebug() << "[AlarmDao] insert failed:" << dbErr;
        return false;
    }
    return true;
}

bool AlarmDao::listLatest(int limit,
                          QList<AlarmEntity> &outList,
                          QString *outError)
{
    outList.clear();

    if (!m_db) {
        if (outError) *outError = QStringLiteral("database instance is null");
        return false;
    }
    if (limit <= 0) limit = 50;

    QString sql = QStringLiteral(
        "SELECT id, sensor_id, device_id, alarm_type, alarm_level, "
        "       value, threshold, alarm_time, message, create_time "
        "FROM t_alarm "
        "ORDER BY alarm_time DESC "
        "LIMIT %1"
    ).arg(QString::number(limit));

    char **table = nullptr;
    int rows = 0, cols = 0;
    QString dbErr;
    int rc = m_db->selectSql(sql, table, rows, cols, &dbErr);
    if (rc != SQLITE_OK) {
        if (outError) *outError = dbErr;
        qDebug() << "[AlarmDao] listLatest select error:" << dbErr;
        m_db->freeTable(table);
        return false;
    }

    // 列顺序对应上面 SELECT
    for (int r = 0; r < rows; ++r) {
        int base = (r + 1) * cols;
        auto at = [&](int c)->QString {
            return QString::fromUtf8(table[base + c]);
        };

        AlarmEntity e;
        e.setId(at(0).toInt());
        e.setSensorId(at(1).toInt());
        e.setDeviceId(at(2).toInt());
        e.setAlarmType(at(3).toInt());
        e.setAlarmLevel(at(4).toInt());
        e.setValue(at(5).toDouble());
        e.setThreshold(at(6).toDouble());

        QDateTime alarmTime = QDateTime::fromString(at(7), "yyyy-MM-dd HH:mm:ss");
        QDateTime createTime= QDateTime::fromString(at(9), "yyyy-MM-dd HH:mm:ss");

        e.setAlarmTime(alarmTime);
        e.setMessage(at(8));
        e.setCreateTime(createTime);

        outList.append(e);
    }

    m_db->freeTable(table);
    return true;
}



bool AlarmDao::queryTypeStats(QMap<int,int> &outCounts,
                              QString *outError)
{
    outCounts.clear();

    if (!m_db) {
        if (outError) *outError = QStringLiteral("database instance is null");
        return false;
    }

    QString sql = QStringLiteral(
        "SELECT alarm_type, COUNT(1) AS cnt "
        "FROM t_alarm "
        "GROUP BY alarm_type"
    );

    char **table = nullptr;
    int rows = 0, cols = 0;
    QString dbErr;
    int rc = m_db->selectSql(sql, table, rows, cols, &dbErr);
    if (rc != SQLITE_OK) {
        if (outError) *outError = dbErr;
        qDebug() << "[AlarmDao] queryTypeStats error:" << dbErr;
        m_db->freeTable(table);
        return false;
    }

    // 列顺序：alarm_type, cnt
    for (int r = 0; r < rows; ++r) {
        int base = (r + 1) * cols;
        auto at = [&](int c)->QString {
            return QString::fromUtf8(table[base + c]);
        };

        int type = at(0).toInt();
        int cnt  = at(1).toInt();
        outCounts[type] += cnt;
    }

    m_db->freeTable(table);
    return true;
}

bool AlarmDao::queryLevelStats(QMap<int,int> &outCounts,
                               QString *outError)
{
    outCounts.clear();

    if (!m_db) {
        if (outError) *outError = QStringLiteral("database instance is null");
        return false;
    }

    QString sql = QStringLiteral(
        "SELECT alarm_level, COUNT(1) AS cnt "
        "FROM t_alarm "
        "GROUP BY alarm_level"
    );

    char **table = nullptr;
    int rows = 0, cols = 0;
    QString dbErr;
    int rc = m_db->selectSql(sql, table, rows, cols, &dbErr);
    if (rc != SQLITE_OK) {
        if (outError) *outError = dbErr;
        qDebug() << "[AlarmDao] queryLevelStats error:" << dbErr;
        m_db->freeTable(table);
        return false;
    }

    // 列顺序：alarm_level, cnt
    for (int r = 0; r < rows; ++r) {
        int base = (r + 1) * cols;
        auto at = [&](int c)->QString {
            return QString::fromUtf8(table[base + c]);
        };

        int level = at(0).toInt();
        int cnt   = at(1).toInt();
        outCounts[level] += cnt;
    }

    m_db->freeTable(table);
    return true;
}
