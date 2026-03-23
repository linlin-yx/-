#include "sensordataentity.h"

int SensorDataEntity::getId() const
{
    return id;
}

void SensorDataEntity::setId(int value)
{
    id = value;
}

int SensorDataEntity::getDeviceId() const
{
    return deviceId;
}

void SensorDataEntity::setDeviceId(int value)
{
    deviceId = value;
}

double SensorDataEntity::getTemperature() const
{
    return temperature;
}

void SensorDataEntity::setTemperature(double value)
{
    temperature = value;
}

double SensorDataEntity::getHumidity() const
{
    return humidity;
}

void SensorDataEntity::setHumidity(double value)
{
    humidity = value;
}

double SensorDataEntity::getIllumination() const
{
    return illumination;
}

void SensorDataEntity::setIllumination(double value)
{
    illumination = value;
}

QDateTime SensorDataEntity::getCollectedAt() const
{
    return collectedAt;
}

void SensorDataEntity::setCollectedAt(const QDateTime &value)
{
    collectedAt = value;
}

QDateTime SensorDataEntity::getCreateTime() const
{
    return createTime;
}

void SensorDataEntity::setCreateTime(const QDateTime &value)
{
    createTime = value;
}

SensorDataEntity::SensorDataEntity()
    : id(-1)
    , deviceId(0)
    , temperature(std::numeric_limits<double>::quiet_NaN())
    , humidity(std::numeric_limits<double>::quiet_NaN())
    , illumination(std::numeric_limits<double>::quiet_NaN())
    , collectedAt()
    , createTime()
{
}

SensorDataEntity SensorDataEntity::makeForInsert(int deviceId,
                                                 double temperature,
                                                 double humidity,
                                                 double illumination,
                                                 const QDateTime &collectedAt)
{
    SensorDataEntity e;
    e.id           = -1;
    e.deviceId     = deviceId;
    e.temperature  = temperature;
    e.humidity     = humidity;
    e.illumination = illumination;
    e.collectedAt  = collectedAt;
    return e;
}
