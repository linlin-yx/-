#include "model/dao/devicedao.h"
#include <QDebug>
#include <QDateTime>

DeviceDao::DeviceDao()
    : m_db(SingleDB::getInstance())
{}

QString DeviceDao::escape(const QString &s) const
{
    QString r = s;
    r.replace("'", "''");
    return r;
}

bool DeviceDao::insertOrUpdateByCode(const DeviceEntity &dev, QString *outError)
{
    if (!m_db) {
        if (outError) *outError = QStringLiteral("database instance is null");
        return false;
    }
    // STEP 1: 准备字段与转义
    const QString codeEsc  = escape(dev.getDeviceCode());
    const QString nameEsc  = escape(dev.getDeviceName());
    const QString remarkEsc= escape(dev.getRemark());

    int  type      = dev.getDeviceType();
    int  channelNo = dev.getChannelNo();
    bool online    = dev.getIsOnline();

    QDateTime ct = dev.getConnectTime();
    if (!ct.isValid()) {
        ct = QDateTime::currentDateTime();
    }
    QString ctStr = ct.toString("yyyy-MM-dd HH:mm:ss");
    QString ctEsc = escape(ctStr);

    // STEP 2: 查询是否已存在该 device_code
    QString selSql = QStringLiteral(
        "SELECT id FROM t_device WHERE device_code='%1'"
    ).arg(codeEsc);

    char **table = nullptr;
    int rows = 0, cols = 0;
    QString selErr;
    int rc = m_db->selectSql(selSql, table, rows, cols, &selErr);
    int existingId = -1;
    if (rc == SQLITE_OK && rows > 0 && cols > 0) {
        // 第一行是表头，从第二行开始是数据
        QString idStr = QString::fromUtf8(table[cols + 0]);
        bool ok = false;
        int id = idStr.toInt(&ok);
        if (ok) existingId = id;
    } else if (rc != SQLITE_OK) {
        if (outError) *outError = selErr;
        qDebug() << "[DeviceDao] select error:" << selErr;
    }
    m_db->freeTable(table);

    QString sql;
    if (existingId < 0) {
        // 2) 没有就插入
        sql = QStringLiteral(
            "INSERT INTO t_device "
            "(device_code, device_name, device_type, channel_no, connect_time, is_online, remark) "
            "VALUES ('%1', '%2', %3, %4, '%5', %6, '%7')"
        ).arg(codeEsc,
              nameEsc,
              QString::number(type),
              QString::number(channelNo),
              ctEsc,
              QString::number(online ? 1 : 0),
              remarkEsc);
    } else {
        // 3) 已存在就更新
        sql = QStringLiteral(
            "UPDATE t_device SET "
            "device_name='%1', device_type=%2, channel_no=%3, "
            "connect_time='%4', is_online=%5, remark='%6' "
            "WHERE id=%7"
        ).arg(nameEsc,
              QString::number(type),
              QString::number(channelNo),
              ctEsc,
              QString::number(online ? 1 : 0),
              remarkEsc,
              QString::number(existingId));
    }

    QString dbErr;
    rc = m_db->execSql(sql, &dbErr);
    if (rc != SQLITE_OK) {
        if (outError) *outError = dbErr;
        qDebug() << "[DeviceDao] execSql failed:" << dbErr;
        return false;
    }
    return true;
}

bool DeviceDao::listAllDevices(QList<DeviceEntity> &outList, QString *outError)
{
    outList.clear();

    if (!m_db) {
        if (outError) *outError = QStringLiteral("database instance is null");
        return false;
    }

    QString sql = QStringLiteral(
        "SELECT id, device_code, device_name, device_type, "
        "       channel_no, connect_time, is_online, remark "
        "FROM t_device "
        "ORDER BY device_type, id"
    );

    char **table = nullptr;
    int rows = 0, cols = 0;
    QString dbErr;
    int rc = m_db->selectSql(sql, table, rows, cols, &dbErr);
    if (rc != SQLITE_OK) {
        if (outError) *outError = dbErr;
        qDebug() << "[DeviceDao] listAllDevices select error:" << dbErr;
        m_db->freeTable(table);
        return false;
    }

    // qres[0..cols-1] 列名，从 [cols..] 开始是第 1 行数据
    for (int r = 0; r < rows; ++r) {
        int base = (r + 1) * cols;
        auto at = [&](int c)->QString {
            return QString::fromUtf8(table[base + c]);
        };

        DeviceEntity dev;
        dev.setId(at(0).toInt());
        dev.setDeviceCode(at(1));
        dev.setDeviceName(at(2));
        dev.setDeviceType(at(3).toInt());
        dev.setChannelNo(at(4).toInt());

        QDateTime ct = QDateTime::fromString(at(5), "yyyy-MM-dd HH:mm:ss");
        dev.setConnectTime(ct);

        dev.setIsOnline(at(6).toInt() == 1);
        dev.setRemark(at(7));

        outList.append(dev);
    }

    m_db->freeTable(table);
    return true;
}


bool DeviceDao::clearAllDevices(QString *outError)
{
    if (!m_db) {
        if (outError) *outError = QStringLiteral("database instance is null");
        return false;
    }

    // 只清摄像头+模拟通道
//     QString sql = QStringLiteral("DELETE FROM t_device WHERE device_type IN (1,2)");
    QString sql = QStringLiteral("DELETE FROM t_device");

    QString dbErr;
    int rc = m_db->execSql(sql, &dbErr);
    if (rc != SQLITE_OK) {
        if (outError) *outError = dbErr;
        qDebug() << "[DeviceDao] clearAllDevices failed:" << dbErr;
        return false;
    }
    return true;
}
