#include "playthread.h"


PlayThread::PlayThread(QString videoPath,qint64 durationSecFromDb)

{
    this->videoPath=videoPath;
    pFormatContext = nullptr;
    pCodecContext  = nullptr;
    decoder        = nullptr;
    pkt            = nullptr;
    frame          = nullptr;
    RGBFrame       = nullptr;
    pSwsContext    = nullptr;
    buffRGB        = nullptr;
    m_dbDurationSec = durationSecFromDb;
    m_rawSeekBaseSec = 0.0;
    speed=1.0;
    av_register_all();
    avdevice_register_all();
    paused=true;
    openVideo();
    findVideoStream();
    openCoder();
    prepareData();
    if (m_dbDurationSec > 0) {
        totalDuration = m_dbDurationSec;
    } else if (pFormatContext && pFormatContext->duration > 0) {
        totalDuration = static_cast<int>(pFormatContext->duration / AV_TIME_BASE);
    } else {
        totalDuration = 0;
    }
//    qDebug()<<"[PlayThread] totalDuration="<<totalDuration;

    // 2) 检测是否 h264 裸流
    const char *fmtName = (pFormatContext && pFormatContext->iformat)
                          ? pFormatContext->iformat->name
                          : "";
    m_isRawH264 = (fmtName && strcmp(fmtName, "h264") == 0);

    // 3) 能不能 seek：
    //    封装格式：只要有总时长就允许 true-seek；
    //    裸 H264：也允许“逻辑 seek”，但用重开+丢帧，不走 av_seek_frame。
    m_canSeek = (totalDuration > 0);
}

int PlayThread::openVideo()
{
    pFormatContext=avformat_alloc_context();
    int res=avformat_open_input(&pFormatContext,videoPath.toUtf8(),nullptr,nullptr);
    if(res!=0)
    {
        qDebug()<<"avformat_open_input fail";
        return -1;
    }
//    qDebug()<<"avformat_open_input success";

    //3.查找流媒体数据
    res =avformat_find_stream_info(pFormatContext,nullptr);
    if(res<0)
    {
        qDebug()<<"avformat_find_stream_info fail";
        return -2;
    }
//    qDebug()<<"avformat_find_stream_info success";
    return 0;
}

int PlayThread::findVideoStream()
{

    videoIndex=-1;
    //4.获取视频流的下标
    for (unsigned int i=0;i<pFormatContext->nb_streams;i++) {
        if(pFormatContext->streams[i]->codec->codec_type==AVMEDIA_TYPE_VIDEO)
        {
            videoIndex=i;
            break;
        }
    }
    if(videoIndex==-1)
    {
        qDebug()<<"find video stream fail";
        return -1;
    }
//    qDebug()<<"find video stream sucess vide_index="<<videoIndex;
    return 0;
}

int PlayThread::openCoder()
{
    pCodecContext=pFormatContext->streams[videoIndex]->codec;
    decoder =avcodec_find_decoder(pCodecContext->codec_id);
    if(decoder==nullptr)
    {
        qDebug()<<"avcodec_find_decoder fail";
        return -1;
    }
//    qDebug()<<"avcodec_find_decoder success";

    int res=avcodec_open2(pCodecContext,decoder,nullptr);
    if(res!=0)
    {
        qDebug()<<"avcodec open fail";
        return -1;
    }
//    qDebug()<<"avcodec open success";
    return 0;
}

void PlayThread::prepareData()
{
    //1.给pkt开辟空间
    pkt = av_packet_alloc();
    if (!pkt) {
        qDebug() << "av_packet_alloc fail";
        return;
    }
    frame   = av_frame_alloc();
    RGBFrame= av_frame_alloc();
    this->frame->width=pCodecContext->width;
    this->frame->height=pCodecContext->height;
    this->frame->format=pCodecContext->pix_fmt;

    this->RGBFrame->width=pCodecContext->width;
    this->RGBFrame->height=pCodecContext->height;
    this->RGBFrame->format=pCodecContext->pix_fmt;

    int numbyteRGB =avpicture_get_size(AV_PIX_FMT_RGB32,pCodecContext->width,pCodecContext->height);

    buffRGB=(uint8_t*)av_malloc(numbyteRGB*sizeof (uint8_t));
    avpicture_fill((AVPicture*)this->RGBFrame,buffRGB,AV_PIX_FMT_RGB32,pCodecContext->width,pCodecContext->height);
    pSwsContext = sws_getContext(
           this->frame->width, this->frame->height, pCodecContext->pix_fmt,
           this->RGBFrame->width, this->RGBFrame->height, AV_PIX_FMT_RGB32,
           SWS_BICUBIC, nullptr, nullptr, nullptr
       );

}

void PlayThread::decodeRGB32()
{
    QString img_path;
    int gpp = -1;
    int count = 0;
    const int baseIntervalMs = 40;
    AVStream *vs = pFormatContext->streams[videoIndex];

    while (!isInterruptionRequested()) {
        {
            QMutexLocker locker(&ffmpegMutex);
            if (m_hasPendingSeek && m_canSeek && totalDuration > 0) {

                int percent = m_pendingSeekPercent;
                m_hasPendingSeek = false;   // 先清掉标记，避免重复处理

                if (!m_isRawH264) {
                    // ==== 普通封装格式：用 av_seek_frame + 流的 time_base ====
                    double targetSec = totalDuration * percent / 100.0;
                    int64_t targetUs = static_cast<int64_t>(targetSec * AV_TIME_BASE);
                    int64_t streamTs = av_rescale_q(targetUs,
                                                    AV_TIME_BASE_Q,
                                                    vs->time_base);

                    int ret = av_seek_frame(pFormatContext,
                                            videoIndex,
                                            streamTs,
                                            AVSEEK_FLAG_BACKWARD | AVSEEK_FLAG_ANY);
                    if (ret >= 0) {
                        avcodec_flush_buffers(pCodecContext);
                        qDebug() << "[PlayThread] seek (container) to" << percent << "% success";
                        count = 0;
                        m_rawSeekBaseSec = 0.0;   // 容器里面不需要 baseSec
                    } else {
                        qDebug() << "[PlayThread] seek (container) to" << percent << "% failed";
                        // 失败就直接禁用后续 seek，避免频繁失败+结束
                        m_canSeek = false;
                    }
                } else {
                    // ==== 裸 H264：重开文件 + 丢帧 ====
                    bool ok = reopenAndSkipForRaw(percent);
                    if (!ok) {
                        qDebug() << "[PlayThread] reopenAndSkipForRaw failed, disable seek";
                        m_canSeek = false;
                    } else {
                        // 重开后重新拿一下 stream
                        if (pFormatContext && videoIndex >= 0 &&
                            videoIndex < (int)pFormatContext->nb_streams) {
                            vs = pFormatContext->streams[videoIndex];
                        }
                        count = 0;
                    }
                }
            }
        }

        if (!paused) {
            msleep(10);
            continue;
        }

        if (av_read_frame(pFormatContext, pkt) != 0) {
//            qDebug() << "read frame end";
            break;
        }

        if (pkt->stream_index == videoIndex) {
            avcodec_decode_video2(pCodecContext, frame, &gpp, pkt);
            if (gpp != 0) {
                sws_scale(pSwsContext,
                          frame->data, frame->linesize,
                          0, pCodecContext->height,
                          RGBFrame->data, RGBFrame->linesize);

                img = QImage((uchar*)buffRGB,
                             RGBFrame->width,
                             RGBFrame->height,
                             QImage::Format_RGB32);
                ++count;
                emit frameRead(img.copy());

                if (totalDuration > 0) {
                    double sec = 0.0;
                    if (!m_isRawH264) {
                        // ===== 普通封装格式：优先用 PTS =====
                        int64_t pts = av_frame_get_best_effort_timestamp(frame);
                        if (pts == AV_NOPTS_VALUE) {
                            if (pkt->pts != AV_NOPTS_VALUE)
                                pts = pkt->pts;
                            else if (pkt->dts != AV_NOPTS_VALUE)
                                pts = pkt->dts;
                        }

                        if (pts != AV_NOPTS_VALUE) {
                            int64_t ptsUs = av_rescale_q(pts, vs->time_base, AV_TIME_BASE_Q);
                            sec = ptsUs / double(AV_TIME_BASE);
                        } else {
                            double fps = 25.0;
                            if (vs->r_frame_rate.num > 0 && vs->r_frame_rate.den > 0) {
                                fps = av_q2d(vs->r_frame_rate);
                            }
                            sec = count / fps;
                        }
                    } else {
                        // ===== 裸 H264：用“起播时间 + 当前帧偏移” =====
                        double fps = 25.0;
                        if (vs->r_frame_rate.num > 0 && vs->r_frame_rate.den > 0) {
                            fps = av_q2d(vs->r_frame_rate);
                        }
                        sec = m_rawSeekBaseSec + count / fps;
                    }

                    int percent = int(sec * 100.0 / totalDuration);
                    if (percent < 0)   percent = 0;
                    if (percent > 100) percent = 100;
                    emit updateProgress(percent);
                }


                msleep(static_cast<int>(baseIntervalMs / speed));
            }
        }

        av_packet_unref(pkt);
    }
}




QString PlayThread::getVideoPath() const
{
    return videoPath;
}

void PlayThread::setVideoPath(const QString &value)
{
    videoPath = value;
}

void PlayThread::run()
{
    decodeRGB32();
}

bool PlayThread::getPaused() const
{
    return paused;
}

void PlayThread::setPaused(bool value)
{
    paused = value;
}

void PlayThread::setSpeed(double factor)
{
    if(factor<0) speed=1.0;
    speed=factor;
}

bool PlayThread::canSeek() const { return m_canSeek; }

void PlayThread::seekToPosition(int positionPercent)
{
    QMutexLocker locker(&ffmpegMutex);

    if (!m_canSeek || totalDuration <= 0) return;

    m_hasPendingSeek     = true;
    m_pendingSeekPercent = positionPercent;

}

void PlayThread::freeDecodeResources()
{
    if (pkt) {
        av_packet_free(&pkt);
        pkt = nullptr;
    }
    if (frame) {
        av_frame_free(&frame);
        frame = nullptr;
    }
    if (RGBFrame) {
        av_frame_free(&RGBFrame);
        RGBFrame = nullptr;
    }
    if (buffRGB) {
        av_free(buffRGB);
        buffRGB = nullptr;
    }
    if (pSwsContext) {
        sws_freeContext(pSwsContext);
        pSwsContext = nullptr;
    }

    if (pCodecContext) {
        avcodec_close(pCodecContext);
        pCodecContext = nullptr;
    }
    if (pFormatContext) {
        avformat_close_input(&pFormatContext);
        pFormatContext = nullptr;
    }
}

/**
 * 针对 h264 裸流的“假 seek”：
 * 1. 释放当前解码环境
 * 2. 重新 open/find/openCoder/prepareData
 * 3. 根据 totalDuration 和 fps 估算目标帧数
 * 4. 从头开始读/解码但不显示，丢掉前面若干帧
 */
bool PlayThread::reopenAndSkipForRaw(int targetPercent)
{
    freeDecodeResources();

    if (openVideo() != 0)        return false;
    if (findVideoStream() != 0)  return false;
    if (openCoder() != 0)        return false;
    prepareData();

    AVStream *vs = pFormatContext->streams[videoIndex];

    double fps = 0.0;
    if (vs->r_frame_rate.num > 0 && vs->r_frame_rate.den > 0) {
        fps = av_q2d(vs->r_frame_rate);
    }
    if (fps <= 0.0) {
        fps = 25.0;  // 没法准确拿到 fps 就假设 25
    }

    double targetSec        = totalDuration * targetPercent / 100.0;
    int64_t targetFrameIdx  = static_cast<int64_t>(fps * targetSec);

    int64_t skipped = 0;
    int got = 0;

    while (!isInterruptionRequested() && skipped < targetFrameIdx) {
        if (av_read_frame(pFormatContext, pkt) != 0) {
            qDebug() << "[PlayThread] raw skip: EOF reached while skipping";
            break;
        }

        if (pkt->stream_index == videoIndex) {
            avcodec_decode_video2(pCodecContext, frame, &got, pkt);
            if (got) {
                ++skipped;
            }
        }
        av_packet_unref(pkt);
    }
    m_rawSeekBaseSec = targetSec;
    qDebug() << "[PlayThread] raw skip done, skipped frames =" << skipped;
    return true;
}


QImage PlayThread::getImg() const
{
    return img;
}

void PlayThread::setImg(const QImage &value)
{
    img = value;
}

