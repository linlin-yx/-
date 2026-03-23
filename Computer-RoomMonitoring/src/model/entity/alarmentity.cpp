#include "alarmentity.h"


AlarmEntity::AlarmEntity()
    : id(0),
      sensorId(0),
      deviceId(0),
      alarmType(0),
      alarmLevel(0),
      value(0.0),
      threshold(0.0)
{}

int AlarmEntity::getId() const
{
    return id;
}

void AlarmEntity::setId(int value)
{
    id = value;
}

int AlarmEntity::getSensorId() const
{
    return sensorId;
}

void AlarmEntity::setSensorId(int value)
{
    sensorId = value;
}

int AlarmEntity::getDeviceId() const
{
    return deviceId;
}

void AlarmEntity::setDeviceId(int value)
{
    deviceId = value;
}

int AlarmEntity::getAlarmType() const
{
    return alarmType;
}

void AlarmEntity::setAlarmType(int value)
{
    alarmType = value;
}

int AlarmEntity::getAlarmLevel() const
{
    return alarmLevel;
}

void AlarmEntity::setAlarmLevel(int value)
{
    alarmLevel = value;
}

double AlarmEntity::getValue() const
{
    return value;
}

void AlarmEntity::setValue(double value)
{
    this->value = value;
}

double AlarmEntity::getThreshold() const
{
    return threshold;
}

void AlarmEntity::setThreshold(double value)
{
    threshold = value;
}

QDateTime AlarmEntity::getAlarmTime() const
{
    return alarmTime;
}

void AlarmEntity::setAlarmTime(const QDateTime &value)
{
    alarmTime = value;
}

QDateTime AlarmEntity::getCreateTime() const
{
    return createTime;
}

void AlarmEntity::setCreateTime(const QDateTime &value)
{
    createTime = value;
}

QString AlarmEntity::getMessage() const
{
    return message;
}

void AlarmEntity::setMessage(const QString &value)
{
    message = value;
}
