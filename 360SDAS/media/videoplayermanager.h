#ifndef VIDEOPLAYERMANAGER_H
#define VIDEOPLAYERMANAGER_H

#include <QString>
#include <opencv2/opencv.hpp>
#include <QObject>
#include <QTimer>
#include <QImage>
#include <QMap>
#include <QMutex>
#include "videoprocessor.h"
#include "videostoragemanager.h"

// 视频播放器状态
struct VideoPlayer {
    cv::VideoCapture* capture;
    QTimer* timer;
    bool isLooping;
    double playbackSpeed;  // 播放倍速

    // 录像相关
    cv::VideoWriter* writer;
    int recordCounter;
    bool isRecording;
    QString recordPath;  // 录像存储路径
    QString currentRecordingPath;  // 当前正在录制的文件完整路径
    cv::Mat firstFrameOfSegment;  // 当前分段的第一帧（用于生成封面）

    // 算法开关
    bool isCarDetectOn;
    bool isLightDetectOn;
    bool isObstacleDetectOn;
    bool isReverseMode;  // 倒车模式标志
    bool isStitchingMode;  // 双路视频拼接模式标志

    // 双路视频拼接相关
    cv::VideoCapture* capture2;  // 第二路视频源

    // 算法资源持久化
    cv::CascadeClassifier carCascade;
    TrafficLightTracker trafficLightTracker;
    TrafficLightTracker obstacleTracker;  // 倒车障碍物跟踪器

    // 用户ID（用于视频上传）
    int32_t userId;

    VideoPlayer()
        : capture(nullptr)
        , timer(nullptr)
        , isLooping(true)
        , playbackSpeed(1.0)
        , writer(nullptr)
        , recordCounter(0)
        , isRecording(false)
        , recordPath("RecordSave/")
        , isCarDetectOn(false)
        , isLightDetectOn(false)
        , isObstacleDetectOn(false)
        , isReverseMode(false)
        , isStitchingMode(false)
        , capture2(nullptr)
        , userId(0)
    {}

    ~VideoPlayer() {
        if (writer) {
            writer->release();
            // 上报已完成的录像文件大小
            if (!currentRecordingPath.isEmpty()) {
                VideoStorageManager::getInstance()->addRecordedFile(currentRecordingPath);
            }
            delete writer;
            writer = nullptr;
        }

        if (capture2) {
            if (capture2->isOpened()) {
                capture2->release();
            }
            delete capture2;
            capture2 = nullptr;
        }
    }
};

class VideoPlayerManager : public QObject
{
    Q_OBJECT

public:
    static VideoPlayerManager* getInstance();

    /**
     * @brief 注册视频播放器（创建新的独立实例）
     * @param videoPath 视频文件路径
     * @param loop 是否循环播放
     * @return 播放器ID，失败返回-1
     */
    int registerPlayer(const QString& videoPath, bool loop = true);

    /**
     * @brief 注册双路视频播放器（用于鸟瞰视角拼接模式）
     * @param path1 第一路视频文件路径
     * @param path2 第二路视频文件路径
     * @param loop 是否循环播放
     * @return 播放器ID，失败返回-1
     */
    int registerDualPlayer(const QString& path1, const QString& path2, bool loop = true);

    /**
     * @brief 注销视频播放器（立即停止并释放资源）
     * @param playerId 播放器ID
     */
    void unregisterPlayer(int playerId);

    /**
     * @brief 获取视频播放器
     * @param playerId 播放器ID
     * @return 播放器指针，不存在返回nullptr
     */
    VideoPlayer* getPlayer(int playerId);

    /**
     * @brief 启动播放
     * @param playerId 播放器ID
     * @param fps 帧率（毫秒间隔），<=0时使用视频原始帧率
     */
    void startPlayer(int playerId, int fps = 0);

    /**
     * @brief 停止播放
     * @param playerId 播放器ID
     */
    void stopPlayer(int playerId);

    /**
     * @brief 获取当前帧（深拷贝，内存安全）
     * @param playerId 播放器ID
     * @param image 输出图像
     * @return 成功返回true，失败返回false
     */
    bool getCurrentFrame(int playerId, QImage& image);

    /**
     * @brief 重置视频到开始位置
     * @param playerId 播放器ID
     */
    void resetVideo(int playerId);

    /**
     * @brief 获取当前播放到第几帧
     * @param playerId 播放器ID
     * @return 当前帧号，失败返回-1
     */
    int getPosFrames(int playerId);

    /**
     * @brief 获取视频总帧数
     * @param playerId 播放器ID
     * @return 总帧数，失败返回-1
     */
    int getTotalFrames(int playerId);

    /**
     * @brief 设置视频跳转到指定帧
     * @param playerId 播放器ID
     * @param framePos 目标帧号
     * @return 成功返回true，失败返回false
     */
    bool setPosFrames(int playerId, int framePos);

    /**
     * @brief 设置播放倍速
     * @param playerId 播放器ID
     * @param speed 倍速（1.0为正常，2.0为2倍速）
     * @return 成功返回true，失败返回false
     */
    bool setPlaybackSpeed(int playerId, double speed);

    /**
     * @brief 开启/关闭录像
     * @param playerId 播放器ID
     * @param enable true=开启，false=关闭
     */
    void setRecording(int playerId, bool enable);

    /**
     * @brief 设置录像存储路径
     * @param playerId 播放器ID
     * @param path 存储路径（如 "RecordSave/DriveModel/"）
     */
    void setRecordPath(int playerId, const QString& path);

    /**
     * @brief 开启/关闭车辆检测
     * @param playerId 播放器ID
     * @param enable true=开启，false=关闭
     */
    void setCarDetect(int playerId, bool enable);

    /**
     * @brief 开启/关闭红绿灯检测
     * @param playerId 播放器ID
     * @param enable true=开启，false=关闭
     */
    void setLightDetect(int playerId, bool enable);

    /**
     * @brief 开启/关闭障碍物检测
     * @param playerId 播放器ID
     * @param enable true=开启，false=关闭
     */
    void setObstacleDetect(int playerId, bool enable);

    /**
     * @brief 开启/关闭倒车模式
     * @param playerId 播放器ID
     * @param enable true=倒车模式，false=正常模式
     */
    void setReverseMode(int playerId, bool enable);

    /**
     * @brief 设置播放器的用户ID（用于视频上传）
     * @param playerId 播放器ID
     * @param userId 用户ID
     */
    void setUserId(int playerId, int32_t userId);

private slots:
    void onTimerTimeout();

signals:
    /**
     * @brief 视频帧准备就绪信号
     * @param playerId 播放器ID
     * @param frame 视频帧（深拷贝，内存安全）
     * @param currentFrame 当前帧号
     * @param totalFrames 总帧数
     */
    void frameReady(int playerId, const QImage& frame, int currentFrame, int totalFrames);

private:
    VideoPlayerManager(QObject *parent = nullptr);
    ~VideoPlayerManager();

    /**
     * @brief 计算播放间隔（根据倍速）
     * @param playerId 播放器ID
     * @return 定时器间隔（毫秒）
     */
    int calculateInterval(int playerId);

    /**
     * @brief 深拷贝转换cv::Mat到QImage（线程安全）
     * @param mat OpenCV图像
     * @return QImage深拷贝
     */
    QImage matToQImage(const cv::Mat& mat);

    /**
     * @brief 处理视频帧（应用算法和录像）
     * @param playerId 播放器ID
     * @param frame 原始帧
     * @param processedFrame 处理后的帧
     */
    void processFrame(int playerId, const cv::Mat& frame, cv::Mat& processedFrame);

    /**
     * @brief 处理双路视频帧（拼接+算法+录像）
     * @param playerId 播放器ID
     * @param frame1 第一路原始帧
     * @param frame2 第二路原始帧
     * @param processedFrame 处理后的帧（拼接后）
     */
    void processFrame(int playerId, const cv::Mat& frame1, const cv::Mat& frame2, cv::Mat& processedFrame);

    /**
     * @brief 停止录像（内部方法，集中处理录像资源释放）
     * @param player 播放器指针
     */
    void stopRecordingInternal(VideoPlayer* player);

    // --- GC 机制 ---
    class Garbo {
    public:
        ~Garbo() {
            if (VideoPlayerManager::instance) {
                delete VideoPlayerManager::instance;
                VideoPlayerManager::instance = nullptr;
            }
        }
    };
    static Garbo garbo;
    // --- GC 机制结束 ---

    static VideoPlayerManager* instance;
    QMap<int, VideoPlayer*> players;
    QMutex mutex;
    int nextPlayerId;
};

#endif // VIDEOPLAYERMANAGER_H
