#ifndef CAMERATHREAD_H
#define CAMERATHREAD_H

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

#include <QString>
#include <QDebug>
#include <QImage>
#include <QMutex>
#include <QThread>
#include "utils/encodetoh264.h"
#include "data/yuvframequeue.h"

/**
 * @brief CameraThread 摄像头采集线程（生产者）
 *
 * 功能：
 * - 使用 FFmpeg 从 dshow / v4l2 打开摄像头
 * - 解码得到原始帧 AVFrame
 * - 转换为：
 *     1) RGB QImage → 发射给 UI 显示
 *     2) YUV420P → 推入 YuvFrameQueue（RecordThread 进行编码）
 *
 * 线程模型：
 * - 循环 av_read_frame → 解码 → 转格式 → emit / push
 * - 通过 requestInterruption() + interruptCallback 中断阻塞 I/O
 */

class CameraThread : public QThread
{
    Q_OBJECT
public:
    explicit CameraThread(QObject *parent = nullptr);
    ~CameraThread() override;
    /**
    * @brief setDeviceName 设置摄像头名称
    * @param deviceName 输入：系统中的摄像头设备名
    */
    void setDeviceName(const QString &deviceName);


    void stop();
    /**
     * @brief setYuvQueue 设置用于存放 YUV 数据的队列（外部分配）
     * @param queue 输入：YuvFrameQueue 指针
     */
    void setYuvQueue(YuvFrameQueue *queue);
signals:
    /**
     * @brief frameRead 采集到 RGB 图像后发射给 UI
     * @param img 输入：当前帧图像
     */
    void frameRead(const QImage &img);

protected:
    /**
     * @brief run 线程入口，负责完整的采集→解码→转换→输出流程
     */
    void run() override;

private:
    bool openCamera();
    bool findVideoStream();
    bool openDecoder();
    bool prepareData();
    void decodeLoop();
    void freeResources();
    /**
     * @brief interruptCallback FFmpeg I/O 中断回调
     * @return 1=要求中断 I/O，0=继续
     */
    static int interruptCallback(void *opaque);

private:
    QString         m_deviceName;
    bool            m_stop = false;

    AVFormatContext *pFormatContext = nullptr;
    AVCodecContext  *pCodecContext  = nullptr;
    AVCodec         *decoder        = nullptr;
    AVPacket        *pkt            = nullptr;
    AVFrame         *frame          = nullptr;
    AVFrame         *RGBFrame       = nullptr;
    SwsContext      *pSwsContext    = nullptr;
    uint8_t         *buffRGB        = nullptr;
    int              videoIndex     = -1;

    // 额外 YUV420P 转换
    AVFrame   *YUVFrame = nullptr;
    uint8_t   *buffYUV  = nullptr;
    SwsContext *pSwsContextYUV = nullptr;

    // 输出给 RecordThread 的队列（消费者）
    int yuvBufferSize  = 0;
    YuvFrameQueue   *m_queue = nullptr;


};


#endif // CAMERATHREAD_H
