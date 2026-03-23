#ifndef VIDEOCONTROLLER_H
#define VIDEOCONTROLLER_H

#include <QObject>
#include <QImage>
#include <QString>
#include <QCameraInfo>
#include <QDateTime>
#include <QDir>
#include <QDebug>
#include <QCoreApplication>

#include "utils/configmanager.h"
#include "thread/camerathread.h"
#include "thread/recordthread.h"
#include "data/yuvframequeue.h"
#include "model/dao/videofiledao.h"
#include "model/entity/videofileentity.h"

/**
 * @brief VideoChannelContext 单个视频通道的上下文环境
 *
 * 包含：
 * - CameraThread：采集线程（生产者）
 * - YuvFrameQueue：帧队列（生产者-消费者缓冲区）
 * - RecordThread：录像线程（消费者）
 * - 当前录制文件路径、开始时间、设备 id 等
 */
struct VideoChannelContext
{
    CameraThread  *cameraThread  = nullptr;
    YuvFrameQueue *yuvQueue      = nullptr;
    RecordThread  *recordThread  = nullptr;

    bool           recording     = false;
    QString        currentFilePath;
    QDateTime      startTime;    // 本次录制开始时间
    int            deviceId   = -1;  // 对应摄像头设备 id
};

/**
 * @brief VideoController 多通道视频采集与录制控制器（单例）
 *
 * 功能：
 * - 根据 config.ini 启动/停止 1~4 通道摄像头采集与录像
 * - 管理 CameraThread + YuvFrameQueue + RecordThread 的生命周期
 * - 利用 VideoFileDao 将录制结果写入数据库（t_video_file）
 * - 对外发出 frameReady 信号给 UI 显示实时画面
 * - 提供按日期分页查询 / 删除录像记录的接口
 */
class VideoController : public QObject
{
    Q_OBJECT
public:
    static VideoController& instance();

    /**
     * @brief startMainChannel 按当前配置启动 1~4 通道
     *
     * 逻辑：
     * - 遍历通道号 1~4
     * - 调用内部 startChannelInternal(channelNo)
     */
    void startMainChannel();
    /**
    * @brief stopMainChannel 停止 1~4 通道
    *
    * 逻辑：
    * - 遍历通道号 1~4
    * - 调用 stopChannelInternal(channelNo)，优雅停线程并写入录像记录
    */
    void stopMainChannel();


    /**
     * @brief reloadFromConfig 配置更新后调用
     * 功能：停止所有通道，再按最新配置重新启动
     */
    void reloadFromConfig();

    /**
     * @brief queryVideosByDate 按日期分页查询录像文件
     * @param date 输入：日期
     * @param page 输入：页码（>=1）
     * @param pageSize 输入：每页条数
     * @param outList 输出：当前页录像记录列表
     * @param outTotalCount 输出：总条数
     * @param outError 输出：错误信息（可为空）
     * @return true=查询成功，false=查询失败
     */
    bool queryVideosByDate(const QDate &date,
                           int page,
                           int pageSize,
                           QVector<VideoFileEntity> &outList,
                           int &outTotalCount,
                           QString *outError = nullptr);
   /**
    * @brief deleteVideoRecord 根据 id 删除一条录像记录
    * @param id 输入：t_video_file 表 id
    * @param outError 输出：错误信息（可为空）
    * @return true=删除成功，false=删除失败
    */
    bool deleteVideoRecord(int id, QString *outError = nullptr);
signals:
    /**
    * @brief frameReady 有新视频帧产生时发射给 UI
    * @param channelNo 输入：通道号（1~4）
    * @param img 输入：当前帧图像（QImage）
    */
    void frameReady(int channelNo, const QImage &img);

private slots:
    /**
    * @brief onMainFrame 保留的主通道帧回调（当前直接转发为 frameReady(1, img)）
    * @param img 输入：主通道图像帧
    */
    void onMainFrame(const QImage &img);

    /**
    * @brief onSegmentFinished RecordThread 一段录制结束时的回调
    * @param filePath 输入：本段录像文件路径
    * @param frameCount 输入：本段录制的视频帧数
    * @param deviceId 输入：关联设备 id
    *
    * 逻辑：
    * - 将本段录像写入 t_video_file
    * - 计算起止时间和时长
    * - 若通道仍处于 recording 状态，则新建下一段 RecordThread
    */
    void onSegmentFinished(const QString &filePath, qint64 frameCount, int deviceId);

private:
    explicit VideoController(QObject *parent = nullptr);
    ~VideoController() override;

    // 禁止拷贝
    VideoController(const VideoController&)            = delete;
    VideoController& operator=(const VideoController&) = delete;

    /**
     * @brief startChannelInternal 启动指定通道的采集与录像
     * @param channelNo 输入：通道号（1~4）
     */
    void startChannelInternal(int channelNo);

    /**
     * @brief stopChannelInternal 停止指定通道，并将录像写入数据库
     * @param channelNo 输入：通道号（1~4）
     */
    void stopChannelInternal(int channelNo);

    /**
     * @brief contextFor 根据通道号获取上下文指针
     * @param channelNo 输入：通道号（1~4）
     * @return 输出：对应的 VideoChannelContext 指针；非法通道返回 nullptr
     */
    VideoChannelContext* contextFor(int channelNo);

private:
    VideoChannelContext m_mainChannel;
    VideoChannelContext m_channels[4];
};

#endif // VIDEOCONTROLLER_H
