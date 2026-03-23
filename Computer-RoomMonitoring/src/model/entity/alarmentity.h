#ifndef ALARMENTITY_H
#define ALARMENTITY_H

#include <QDateTime>

class AlarmEntity
{
public:
    AlarmEntity();

    int getId() const;
    void setId(int value);

    int getSensorId() const;
    void setSensorId(int value);

    int getDeviceId() const;
    void setDeviceId(int value);

    int getAlarmType() const;
    void setAlarmType(int value);

    int getAlarmLevel() const;
    void setAlarmLevel(int value);

    double getValue() const;
    void setValue(double value);

    double getThreshold() const;
    void setThreshold(double value);

    QDateTime getAlarmTime() const;
    void setAlarmTime(const QDateTime &value);

    QDateTime getCreateTime() const;
    void setCreateTime(const QDateTime &value);

    QString getMessage() const;
    void setMessage(const QString &value);

private:
    int       id;          // t_alarm.id
    int       sensorId;    // t_alarm.sensor_id，可为 0/NULL
    int       deviceId;    // t_alarm.device_id
    int       alarmType;   // 1=温度 2=湿度 3=光照（见 schema.sql）
    int       alarmLevel;  // 1=一般 2=严重
    double    value;       // 实际值
    double    threshold;   // 阈值
    QDateTime alarmTime;   // 告警时间
    QDateTime createTime;  // 记录创建时间
    QString   message;     // 描述
};

#endif // ALARMENTITY_H
