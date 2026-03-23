#include "videofileentity.h"

VideoFileEntity::VideoFileEntity()
{

}

int VideoFileEntity::getId() const
{
    return id;
}

void VideoFileEntity::setId(int value)
{
    id = value;
}

QString VideoFileEntity::getFilePath() const
{
    return filePath;
}

void VideoFileEntity::setFilePath(const QString &value)
{
    filePath = value;
}

QDateTime VideoFileEntity::getStartTime() const
{
    return startTime;
}

void VideoFileEntity::setStartTime(const QDateTime &value)
{
    startTime = value;
}

QDateTime VideoFileEntity::getEndTime() const
{
    return endTime;
}

void VideoFileEntity::setEndTime(const QDateTime &value)
{
    endTime = value;
}

qint64 VideoFileEntity::getDurationSec() const
{
    return durationSec;
}

void VideoFileEntity::setDurationSec(const qint64 &value)
{
    durationSec = value;
}

qint64 VideoFileEntity::getFileSizeBytes() const
{
    return fileSizeBytes;
}

void VideoFileEntity::setFileSizeBytes(const qint64 &value)
{
    fileSizeBytes = value;
}

int VideoFileEntity::getDeviceId() const
{
    return deviceId;
}

void VideoFileEntity::setDeviceId(int value)
{
    deviceId = value;
}

QDateTime VideoFileEntity::getCreateTime() const
{
    return createTime;
}

void VideoFileEntity::setCreateTime(const QDateTime &value)
{
    createTime = value;
}
