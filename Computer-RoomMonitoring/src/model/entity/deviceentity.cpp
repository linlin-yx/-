#include "deviceentity.h"

DeviceEntity::DeviceEntity()
{

}

int DeviceEntity::getId() const
{
    return id;
}

void DeviceEntity::setId(int value)
{
    id = value;
}

QString DeviceEntity::getDeviceCode() const
{
    return deviceCode;
}

void DeviceEntity::setDeviceCode(const QString &value)
{
    deviceCode = value;
}

QString DeviceEntity::getDeviceName() const
{
    return deviceName;
}

void DeviceEntity::setDeviceName(const QString &value)
{
    deviceName = value;
}

int DeviceEntity::getDeviceType() const
{
    return deviceType;
}

void DeviceEntity::setDeviceType(int value)
{
    deviceType = value;
}

int DeviceEntity::getChannelNo() const
{
    return channelNo;
}

void DeviceEntity::setChannelNo(int value)
{
    channelNo = value;
}

QDateTime DeviceEntity::getConnectTime() const
{
    return connectTime;
}

void DeviceEntity::setConnectTime(const QDateTime &value)
{
    connectTime = value;
}

bool DeviceEntity::getIsOnline() const
{
    return isOnline;
}

void DeviceEntity::setIsOnline(bool value)
{
    isOnline = value;
}

QString DeviceEntity::getRemark() const
{
    return remark;
}

void DeviceEntity::setRemark(const QString &value)
{
    remark = value;
}
