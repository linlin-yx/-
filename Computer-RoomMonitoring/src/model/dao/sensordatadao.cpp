#include "sensordatadao.h"
#include <QDebug>

SensorDataDao::SensorDataDao()
    : m_db(SingleDB::getInstance())
{}

bool SensorDataDao::insert(const SensorDataEntity &entity, QString *outError)
{
    if (!m_db) {
        if (outError) *outError = QStringLiteral("database instance is null");
        return false;
    }

    // 1. 通过 get方法 取出字段
    int    deviceId  = entity.getDeviceId();     // 暂时没有多设备可以先 0 或 -1
    double    temp      = entity.getTemperature();
    double    humi      = entity.getHumidity();
    double    light     = entity.getIllumination();
    QDateTime collected = entity.getCollectedAt();
    QDateTime create = entity.getCollectedAt();

    if (!collected.isValid()) {
        collected = QDateTime::currentDateTime();
    }
    if (!create.isValid()) {
        create = QDateTime::currentDateTime();
    }

    const QString collectedStr = collected.toString("yyyy-MM-dd HH:mm:ss");
    const QString collectedEsc = escapeSqlString(collectedStr);
    const QString createStr = collected.toString("yyyy-MM-dd HH:mm:ss");
    const QString createEsc = escapeSqlString(createStr);

    // device_id 允许为 NULL，所以这里做个转换：
    QString deviceIdSql;
    if (deviceId > 0) {
        deviceIdSql = QString::number(deviceId);
    } else {
        deviceIdSql = "NULL";
    }

    // 2. 拼 SQL
    QString sql = QStringLiteral(
        "INSERT INTO t_sensor_data "
        "(device_id, temperature, humidity, illumination, collected_at,create_time) "
        "VALUES (%1, %2, %3, %4, '%5','%6')"
    ).arg(
        deviceIdSql,
        QString::number(temp,  'f', 2),
        QString::number(humi,  'f', 2),
        QString::number(light, 'f', 2),
        collectedEsc,
        createEsc
    );

    // 3. 执行
    QString err;
    int rc = m_db->execSql(sql, &err);
    if (rc != SQLITE_OK) {
        if (outError) *outError = err;
        qDebug() << "[SensorDataDao] insert failed:" << err;
        return false;
    }

    return true;
}

QString SensorDataDao::escapeSqlString(const QString &s) const
{
    QString res = s;
    res.replace("'", "''");   // Sqlite 里单引号 → 两个单引号转义
    return res;
}



bool SensorDataDao::queryTodayMinMax(double &outMin,
                                     double &outMax,
                                     QString *outError)
{
    outMin = std::numeric_limits<double>::quiet_NaN();
    outMax = std::numeric_limits<double>::quiet_NaN();

    if (!m_db) {
        if (outError) *outError = QStringLiteral("database instance is null");
        return false;
    }

    QDate today = QDate::currentDate();
    QString start = today.toString("yyyy-MM-dd") + " 00:00:00";
    QString end   = today.addDays(1).toString("yyyy-MM-dd") + " 00:00:00";

    QString sql = QStringLiteral(
        "SELECT MIN(temperature), MAX(temperature) "
        "FROM t_sensor_data "
        "WHERE collected_at >= '%1' AND collected_at < '%2'"
    ).arg(start, end);

    char **table = nullptr;
    int rows = 0, cols = 0;
    QString dbErr;
    int rc = m_db->selectSql(sql, table, rows, cols, &dbErr);
    if (rc != SQLITE_OK) {
        if (outError) *outError = dbErr;
        qDebug() << "[SensorDataDao] queryTodayMinMax select error:" << dbErr;
        m_db->freeTable(table);
        return false;
    }

    if (rows > 0 && cols >= 2) {
        // 第 0 行是表头，从 index=cols 开始是第一行
        QString minStr = QString::fromUtf8(table[cols + 0]);
        QString maxStr = QString::fromUtf8(table[cols + 1]);
        bool okMin = false, okMax = false;
        double mn = minStr.toDouble(&okMin);
        double mx = maxStr.toDouble(&okMax);
        if (okMin) outMin = mn;
        if (okMax) outMax = mx;
    }

    m_db->freeTable(table);
    return true;
}

bool SensorDataDao::queryLastNDaysMinMax(int days,
                                         QList<DailyTempStat> &outStats,
                                         QString *outError)
{
    outStats.clear();

    if (!m_db) {
        if (outError) *outError = QStringLiteral("database instance is null");
        return false;
    }

    if (days <= 0) days = 7;

    QDate today     = QDate::currentDate();
    QDate startDate = today.addDays(1 - days);   // 最近 days 天（含今天）

    QString start = startDate.toString("yyyy-MM-dd") + " 00:00:00";
    QString end   = today.addDays(1).toString("yyyy-MM-dd") + " 00:00:00";

    QString sql = QStringLiteral(
        "SELECT date(collected_at) AS d, "
        "       MIN(temperature)   AS min_temp, "
        "       MAX(temperature)   AS max_temp "
        "FROM t_sensor_data "
        "WHERE collected_at >= '%1' AND collected_at < '%2' "
        "GROUP BY d "
        "ORDER BY d"
    ).arg(start, end);

    char **table = nullptr;
    int rows = 0, cols = 0;
    QString dbErr;
    int rc = m_db->selectSql(sql, table, rows, cols, &dbErr);
    if (rc != SQLITE_OK) {
        if (outError) *outError = dbErr;
        qDebug() << "[SensorDataDao] queryLastNDaysMinMax select error:" << dbErr;
        m_db->freeTable(table);
        return false;
    }

    // 列顺序：d, min_temp, max_temp
    for (int r = 0; r < rows; ++r) {
        int base = (r + 1) * cols;
        auto at = [&](int c)->QString {
            return QString::fromUtf8(table[base + c]);
        };

        DailyTempStat st;
        st.date = QDate::fromString(at(0), "yyyy-MM-dd");

        bool ok1 = false, ok2 = false;
        double mn = at(1).toDouble(&ok1);
        double mx = at(2).toDouble(&ok2);
        if (ok1) st.minTemp = mn;
        if (ok2) st.maxTemp = mx;

        outStats.append(st);
    }

    m_db->freeTable(table);

    for (const DailyTempStat &st : outStats) {
        qDebug().nospace()
            << "[SensorDataDao] day=" << st.date.toString("yyyy-MM-dd")
            << " min=" << (std::isnan(st.minTemp)
                           ? QStringLiteral("NaN")
                           : QString::number(st.minTemp, 'f', 2))
            << " max=" << (std::isnan(st.maxTemp)
                           ? QStringLiteral("NaN")
                           : QString::number(st.maxTemp, 'f', 2));
    }
    return true;
}
