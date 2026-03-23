#ifndef VIDEOFILEENTITY_H
#define VIDEOFILEENTITY_H

#include <QString>
#include <QDateTime>

class VideoFileEntity
{
public:
    VideoFileEntity();


    int getId() const;
    void setId(int value);

    QString getFilePath() const;
    void setFilePath(const QString &value);

    QDateTime getStartTime() const;
    void setStartTime(const QDateTime &value);

    QDateTime getEndTime() const;
    void setEndTime(const QDateTime &value);

    qint64 getDurationSec() const;
    void setDurationSec(const qint64 &value);

    qint64 getFileSizeBytes() const;
    void setFileSizeBytes(const qint64 &value);

    int getDeviceId() const;
    void setDeviceId(int value);

    QDateTime getCreateTime() const;

    void setCreateTime(const QDateTime &value);

private:
    int       id = -1;
    QString   filePath;
    QDateTime startTime;
    QDateTime endTime;
    qint64    durationSec    = -1;
    qint64    fileSizeBytes  = -1;
    int       deviceId       = -1;
    QDateTime createTime;
};

#endif // VIDEOFILEENTITY_H
