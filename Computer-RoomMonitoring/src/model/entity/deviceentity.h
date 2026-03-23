#ifndef DEVICEENTITY_H
#define DEVICEENTITY_H

#include <QString>
#include <QDateTime>
class DeviceEntity
{
public:
    DeviceEntity();

    int getId() const;
    void setId(int value);

    QString getDeviceCode() const;
    void setDeviceCode(const QString &value);

    QString getDeviceName() const;
    void setDeviceName(const QString &value);

    int getDeviceType() const;
    void setDeviceType(int value);

    int getChannelNo() const;
    void setChannelNo(int value);

    QDateTime getConnectTime() const;
    void setConnectTime(const QDateTime &value);

    bool getIsOnline() const;
    void setIsOnline(bool value);

    QString getRemark() const;
    void setRemark(const QString &value);

private:
    int       id;
    QString   deviceCode;
    QString   deviceName;
    int       deviceType;
    int       channelNo;
    QDateTime connectTime;
    bool      isOnline;
    QString   remark;
};

#endif // DEVICEENTITY_H
