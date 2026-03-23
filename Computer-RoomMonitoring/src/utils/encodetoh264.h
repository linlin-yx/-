#ifndef ENCODETOH264_H
#define ENCODETOH264_H
#include <QString>
#include <QDebug>
//使用ffmpeg环境，引用库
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
 * @brief EncodeToH264 FFmpeg 封装的 H.264 编码器
 *
 * 功能：
 * - 通过 prepareEncode() 创建输出文件（自动命名或外部指定）
 * - encodeFrame() 逐帧写入编码数据
 * - flush() / writeTailer() 完成尾部写入并关闭文件
 *
 * 被 RecordThread 调用。
 */

class EncodeToH264
{
public:
    EncodeToH264();
    /**
     * @brief setHY 设定输出视频宽高
     * @param w 输入：宽
     * @param h 输入：高
     */
    void setHY(int w, int h);
    /**
     * @brief prepareEncode 创建编码器、封装格式、文件流等
     */
    void prepareEncode();

    /**
    * @brief encodeFrame 编码一帧 YUV420P
    * @param YUV 输入：原始帧指针
    */
    void encodeFrame(AVFrame *YUV);

    /**
     * @brief wirteTailer 写入文件尾部并关闭文件
     */
    void wirteTailer();

    QString getFileOutputPath() const;
    void setFileOutputPath(const QString &value);

    /**
     * @brief flush 发送空帧，强制输出编码缓冲区剩余数据
     */
    void flush();

private:
    AVFormatContext *pFormatContext;
    AVCodecContext *pCodecContext;
    AVCodec* encoder;
    AVStream *newStream;
    AVOutputFormat *outputformat;
    AVPacket *pkt;
    int w,h;
    int pkt_index;
    QString fileOutputPath;
};

#endif // ENCODETOH264_H
