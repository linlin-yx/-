#ifndef PLAYTHREAD_H
#define PLAYTHREAD_H
#include <QThread>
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
#include "string.h"

/**
 * @brief PlayThread 视频播放解码线程
 *
 * 功能：
 * - 打开媒体文件并查找视频流
 * - 解码为 RGB32 图像帧 → 通过信号传给 UI 绘制
 * - 支持倍速、播放/暂停、进度条 seek
 * - 支持封装格式 seek（mp4/mkv），以及裸流 H264 的“伪 seek”
 *
 * 注意：
 * - 线程内部使用 sws_scale 进行解码格式转换
 * - 该线程负责解码 + 播放逻辑，不负责 UI 展示
 */

class PlayThread:public QThread
{
     Q_OBJECT
public:
    /**
    * @brief PlayThread 构造函数
    * @param videoPath 输入：视频文件路径
    * @param durationSecFromDb 输入：数据库记录的文件时长秒（若无可为 -1）
    */
    PlayThread(QString videoPath,qint64 durationSecFromDb = -1);

    int openVideo(); // 打开文件

    int findVideoStream(); // 查找视频流

    int openCoder(); // 打开解码器

    void prepareData();  // 申请 AVFrame、RGB 缓冲区、SWS 上下文

    void decodeRGB32(); // 主解码循环（run 中调用）


    QString getVideoPath() const;

    void setVideoPath(const QString &value);

    QImage getImg() const;
    void setImg(const QImage &value);

    bool getPaused() const;
    void setPaused(bool value);

    void setSpeed(double factor); //设置倍数

    bool    canSeek() const;



protected:
    void run();

signals:
    void frameRead(const QImage &img);
    void updateProgress(int position);
public slots:
    void seekToPosition(int position);//进度条位置定位


private:
    bool reopenAndSkipForRaw(int targetPercent);
    void freeDecodeResources();
private:
    QString videoPath;
    AVFormatContext *pFormatContext;
    int videoIndex;
    AVCodecContext *pCodecContext;
    AVCodec* decoder;
    AVPacket *pkt;
    AVFrame *frame,*RGBFrame;
    SwsContext *pSwsContext;
    QImage img;
    uint8_t *buffRGB;
    volatile  bool paused;
    double speed  = 1.0;   // 倍速，默认 1.0
    qint64 totalDuration   = 0;    // 视频总时长（秒）
    int currentPosition = 0;    // 当前播放进度（秒）
    QMutex ffmpegMutex;
    bool m_hasPendingSeek      = false;
    int  m_pendingSeekPercent  = 0;
    bool m_canSeek             = false;
    bool m_isRawH264        = false;
    qint64 m_dbDurationSec = -1;      // 从 DB 传来的时长
    double m_rawSeekBaseSec   = 0.0;

};

#endif // PLAYTHREAD_H
