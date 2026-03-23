#ifndef RECORDTHREAD_H
#define RECORDTHREAD_H

#include <QThread>
#include "data/yuvframequeue.h"
#include "utils/encodetoh264.h"

extern "C"
{
    #include "libavcodec/avcodec.h"            //编解码库，最重要的模块之一
    #include "libavdevice/avdevice.h"            //输入输出设备库；读取摄像头的
    #include "libavfilter/avfilter.h"            //音视频滤镜库；进行音视频处理与编辑
    #include "libavformat/avformat.h"            //文件格式和协议库
    #include "libavutil/avutil.h"                //音视频处理
    #include "libswresample/swresample.h"    //音频重采样
    #include "libswscale/swscale.h"            //图像进行格式转换
}

/**
 * @brief RecordThread 录像线程（消费者）
 *
 * 功能：
 * - 从 YuvFrameQueue 不断取出 YUV420P 数据（pop）
 * - 使用 EncodeToH264 进行编码写入 .h264 文件
 * - 支持最大帧数切段（分段录制）
 *
 * 线程模型：
 * CameraThread(push) → YuvFrameQueue → RecordThread(pop → encode)
 */
class RecordThread : public QThread
{
    Q_OBJECT
public:
    /**
     * @brief RecordThread 构造函数
     * @param queue 输入：YUV 帧队列（外部分配，不负责释放）
     * @param parent 输入：父对象
     */

    explicit RecordThread(YuvFrameQueue *queue, QObject *parent = nullptr);
    ~RecordThread() override;

    /**
     * @brief setOutputFilePath 设置输出文件路径
     * @param path 输入：完整文件路径
     */
    void setOutputFilePath(const QString &path);
    /**
     * @brief frameCount 当前已编码的帧数
     * @return 输出：帧数
     */
    qint64 frameCount() const;
    void setFrameCount(const qint64 &frameCount);

    double fps() const;
    void setFps(double fps);

    qint64 maxFrames() const;
    void setMaxFrames(const qint64 &maxFrames);

    int deviceId() const;
    void setDeviceId(int deviceId);
    void stop();

protected:
    void run() override;

signals:
    /**
    * @brief segmentFinished 一段录像完成时通知上层写数据库
    * @param filePath 输出：生成的文件路径
    * @param frameCount 输出：编码的帧数
    * @param deviceId 输出：关联摄像头设备 id
    */
    void segmentFinished(const QString &filePath, qint64 frameCount, int deviceId);

private:
    // 输入队列（生产者→消费者链路）
    YuvFrameQueue *m_queue = nullptr;   //来自外部的队列（不负责销毁）

    AVFrame  *m_yuvFrame   = nullptr;   // 复用的 AVFrame
    uint8_t  *m_buffYUV    = nullptr;   // 复用的 YUV 缓冲区
    int       m_yuvSize    = 0;

    QString   m_outputFilePath;
    EncodeToH264 *encoder;

    qint64 m_frameCount = 0;
    double m_fps        = 25.0;

    qint64    m_frameIndex = 0;
    qint64    m_maxFrames  = 0;
    int       m_deviceId   = -1;   // 已编码的帧数

    void freeResources();
};

#endif // RECORDTHREAD_H
