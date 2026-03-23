#ifndef TRANSCODER_H
#define TRANSCODER_H

#include <QString>
#include <QDebug>
#include <QImage>
#include <QMessageBox>

extern "C" {
    #include "libavcodec/avcodec.h"
    #include "libavdevice/avdevice.h"
    #include "libavformat/avformat.h"
    #include "libavutil/avutil.h"
    #include "libswscale/swscale.h"
}

/**
 * @brief Transcoder 简易视频转码器（负责将源文件转为 MP4/FLV/MKV）
 *
 * 功能：
 * - 按输入文件路径打开媒体源（封装格式 + 视频码流）
 * - 根据输出文件扩展名创建正确的封装格式（mp4/flv/mkv）
 * - 逐包读取原始码流并重写到目标文件（保持原编码，不重新编码）
 * - 转码成功后生成一个新的可播放文件
 *
 * 特点：
 * - 不进行重新压缩，仅重新封包，不损伤画质
 * - 若源文件为 H264 裸流，依旧可以封装成 mp4/mkv 等
 */
class Transcoder
{
public:
    /**
     * @brief Transcoder 构造器
     * @param inputFilePath 输入：源文件路径
     * @param outputFilePath 输入：目标视频路径（包含扩展名）
     */
    explicit Transcoder(const QString &inputFilePath, const QString &outputFilePath);
    ~Transcoder();
    /**
     * @brief transcode 执行整个转码过程（解封装 → 重封装）
     * @return 输出：true = 成功 / false = 失败
     */
    bool transcode(); // 转码

    /**
     * @brief initDecode 初始化解封装：打开源文件、查找视频流
     */
    void initDecode();
    /**
     * @brief initEncode 初始化封装：创建输出文件、拷贝流参数
     */
    void initEncode();

private:
    QString m_inPath;
    QString m_outPath;

    AVFormatContext *m_ifmtCtx  = nullptr;   // 输入
    AVFormatContext *m_ofmtCtx  = nullptr;   // 输出
    AVStream        *m_inVideo  = nullptr;   // 输入视频流
    AVStream        *m_outVideo = nullptr;   // 输出视频流
    AVPacket *m_pkt;
    int              m_videoIndex = -1;

};

#endif // TRANSCODER_H
