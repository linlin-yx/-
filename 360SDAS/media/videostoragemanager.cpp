#include "videostoragemanager.h"
#include <QFile>
#include <QDebug>
#include <QCoreApplication>
#include <QDirIterator>
#include <QDateTime>
#include <algorithm>

VideoStorageManager* VideoStorageManager::instance = nullptr;
VideoStorageManager::Garbo VideoStorageManager::garbo;

VideoStorageManager* VideoStorageManager::getInstance()
{
    if (instance == nullptr) {
        instance = new VideoStorageManager();
    }
    return instance;
}

VideoStorageManager::VideoStorageManager()
    : autoDeleteEnabled(true)
{
    storagePath = QCoreApplication::applicationDirPath() + "/RecordSave";
    maxStorageSizeBytes = 100ULL * 1024 * 1024 * 1024;

    QDir dir(storagePath);
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    currentUsedSizeBytes = calculateTotalSize(storagePath);

    int usedMB = static_cast<int>(currentUsedSizeBytes / (1024 * 1024));
    int usedPercent = maxStorageSizeBytes > 0 ? static_cast<int>((currentUsedSizeBytes * 100) / maxStorageSizeBytes) : 0;
    qDebug() << "[存储管理][信息] 系统启动扫盘完成。当前已用:" << usedMB << "MB / 最大限制:" << getMaxStorageSizeGB() << "GB (使用率:" << usedPercent << "%)";
}

void VideoStorageManager::setAutoDeleteEnabled(bool enabled)
{
    QMutexLocker locker(&mutex);
    autoDeleteEnabled = enabled;
    qDebug() << "[存储管理][信息] 自动清理功能已" << (enabled ? "开启" : "关闭");
}

void VideoStorageManager::setMaxStorageSize(int sizeGB)
{
    maxStorageSizeBytes = static_cast<quint64>(sizeGB) * 1024 * 1024 * 1024;
    qDebug() << "[存储管理][信息] 已设置最大存储容量:" << sizeGB << "GB";
}

bool VideoStorageManager::ensureFreeSpace(quint64 requiredBytes)
{
    QMutexLocker locker(&mutex);

    quint64 projectedUsage = currentUsedSizeBytes + requiredBytes;
    if (projectedUsage <= maxStorageSizeBytes) {
        return true;
    }

    if (!autoDeleteEnabled) {
        int requiredMB = static_cast<int>(requiredBytes / (1024 * 1024));
        int freeMB = static_cast<int>((maxStorageSizeBytes - currentUsedSizeBytes) / (1024 * 1024));
        qWarning() << "[存储管理][错误] 存储空间不足且自动清理已关闭，需要:" << requiredMB << "MB, 当前可用:" << freeMB << "MB";
        return false;
    }

    int requiredMB = static_cast<int>(requiredBytes / (1024 * 1024));
    int currentUsedMB = static_cast<int>(currentUsedSizeBytes / (1024 * 1024));
    int maxMB = static_cast<int>(maxStorageSizeBytes / (1024 * 1024));
    qDebug() << "[存储管理][信息] 存储空间不足，开始自动清理。需要:" << requiredMB << "MB, 当前已用:" << currentUsedMB << "MB, 最大限制:" << maxMB << "MB";

    int maxAttempts = 100;
    int attempts = 0;

    while (currentUsedSizeBytes + requiredBytes > maxStorageSizeBytes && attempts < maxAttempts) {
        if (!deleteOldestFiles(requiredBytes)) {
            qWarning() << "[存储管理][错误] 自动清理失败，已尝试" << attempts << "次仍无法释放足够空间";
            return false;
        }
        attempts++;
    }

    if (attempts >= maxAttempts) {
        qWarning() << "[存储管理][错误] 达到最大清理次数(" << maxAttempts << "次)，存储空间仍不足";
        return false;
    }

    int newUsedMB = static_cast<int>(currentUsedSizeBytes / (1024 * 1024));
    int freeMB = static_cast<int>((maxStorageSizeBytes - currentUsedSizeBytes) / (1024 * 1024));
    qDebug() << "[存储管理][信息] 自动清理完成，已释放足够空间。当前总占用:" << newUsedMB << "MB, 可用空间:" << freeMB << "MB";

    return true;
}

quint64 VideoStorageManager::calculateTotalSize(const QString& directory) const
{
    quint64 totalSize = 0;
    QDir dir(directory);

    if (!dir.exists()) {
        return totalSize;
    }

    QStringList videoExtensions = {"*.mp4", "*.avi", "*.mkv", "*.mov", "*.flv", "*.wmv"};

    QDirIterator it(directory, videoExtensions, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        totalSize += static_cast<quint64>(it.fileInfo().size());
    }

    return totalSize;
}

bool VideoStorageManager::deleteOldestFiles(quint64 requiredFreeSpace)
{
    QList<QFileInfo> videoFiles;
    QDir dir(storagePath);

    if (dir.exists()) {
        QStringList videoExtensions = {"*.mp4", "*.avi", "*.mkv", "*.mov", "*.flv", "*.wmv"};
        QDirIterator it(storagePath, videoExtensions, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            it.next();
            videoFiles.append(it.fileInfo());
        }
    }

    if (videoFiles.isEmpty()) {
        qWarning() << "[存储管理][警告] 没有可删除的视频文件";
        return false;
    }

    std::sort(videoFiles.begin(), videoFiles.end(),
        [](const QFileInfo& a, const QFileInfo& b) {
            return a.lastModified().toMSecsSinceEpoch() < b.lastModified().toMSecsSinceEpoch();
        });

    quint64 freedSpace = 0;
    int deletedCount = 0;

    for (const QFileInfo& fileInfo : videoFiles) {
        if (!fileInfo.exists()) {
            qWarning() << "[存储管理][警告] 文件已不存在，跳过:" << fileInfo.filePath();
            continue;
        }

        quint64 fileSize = static_cast<quint64>(fileInfo.size());

        if (QFile::remove(fileInfo.absoluteFilePath())) {
            currentUsedSizeBytes -= fileSize;
            freedSpace += fileSize;
            deletedCount++;

            int freedMB = static_cast<int>(fileSize / (1024 * 1024));
            qDebug() << "[存储管理][信息] 触发自动清理：正在删除最旧视频文件 [" << fileInfo.fileName() << "]，已释放" << freedMB << "MB空间";

            if (freedSpace >= requiredFreeSpace) {
                break;
            }
        } else {
            qWarning() << "[存储管理][警告] 删除文件失败:" << fileInfo.filePath();
        }
    }

    int totalUsedMB = static_cast<int>(currentUsedSizeBytes / (1024 * 1024));
    qDebug() << "[存储管理][信息] 自动清理完成，共删除" << deletedCount << "个文件，释放" << static_cast<int>(freedSpace / (1024 * 1024)) << "MB，当前总占用:" << totalUsedMB << "MB";

    return freedSpace >= requiredFreeSpace;
}

int VideoStorageManager::getCurrentUsedSizeGB() const
{
    return static_cast<int>(currentUsedSizeBytes / (1024 * 1024 * 1024));
}

int VideoStorageManager::getMaxStorageSizeGB() const
{
    return static_cast<int>(maxStorageSizeBytes / (1024 * 1024 * 1024));
}

void VideoStorageManager::addRecordedFile(const QString& filePath)
{
    QMutexLocker locker(&mutex);

    QFileInfo fileInfo(filePath);
    if (!fileInfo.exists()) {
        qWarning() << "[存储管理][警告] 文件不存在，无法添加到存储统计:" << filePath;
        return;
    }

    quint64 fileSize = static_cast<quint64>(fileInfo.size());
    currentUsedSizeBytes += fileSize;

    int fileSizeMB = static_cast<int>(fileSize / (1024 * 1024));
    int totalUsedMB = static_cast<int>(currentUsedSizeBytes / (1024 * 1024));
    qDebug() << "[存储管理][信息] 检测到新录像文件入库，更新存储统计 (文件:" << fileInfo.fileName() << ", 大小:" << fileSizeMB << "MB, 当前总占用:" << totalUsedMB << "MB)";
}

void VideoStorageManager::refreshStorageTally()
{
    QMutexLocker locker(&mutex);

    currentUsedSizeBytes = calculateTotalSize(storagePath);

    int totalUsedMB = static_cast<int>(currentUsedSizeBytes / (1024 * 1024));
    qDebug() << "[存储管理][信息] 存储统计已刷新，当前总占用:" << totalUsedMB << "MB";
}
