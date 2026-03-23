#ifndef VIDEOSTORAGEMANAGER_H
#define VIDEOSTORAGEMANAGER_H

#include <QString>
#include <QFileInfo>
#include <QDir>
#include <QMutex>

class VideoStorageManager
{
public:
    static VideoStorageManager* getInstance();

    // 设置最大存储大小（GB）
    void setMaxStorageSize(int sizeGB);

    // 设置是否启用自动删除
    void setAutoDeleteEnabled(bool enabled);

    // 预留空间接口（如果空间不足，自动删除旧文件）
    bool ensureFreeSpace(quint64 requiredBytes);

    // 录像文件增量更新接口
    void addRecordedFile(const QString& filePath);

    // 刷新存储统计（手动删除文件后调用）
    void refreshStorageTally();

private:
    VideoStorageManager();
    ~VideoStorageManager() = default;

    // --- GC 机制 ---
    class Garbo {
    public:
        ~Garbo() {
            if (VideoStorageManager::instance) {
                delete VideoStorageManager::instance;
                VideoStorageManager::instance = nullptr;
            }
        }
    };
    static Garbo garbo;
    // --- GC 机制结束 ---

    // 内部辅助方法
    int getCurrentUsedSizeGB() const;
    int getMaxStorageSizeGB() const;
    quint64 calculateTotalSize(const QString& directory) const;
    bool deleteOldestFiles(quint64 requiredFreeSpace);

    static VideoStorageManager* instance;
    mutable QMutex mutex;
    QString storagePath;
    quint64 maxStorageSizeBytes;
    quint64 currentUsedSizeBytes;
    bool autoDeleteEnabled;
};

#endif // VIDEOSTORAGEMANAGER_H
