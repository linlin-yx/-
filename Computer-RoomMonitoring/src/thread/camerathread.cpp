#include "camerathread.h"
#include <QDebug>

CameraThread::CameraThread(QObject *parent)
    : QThread(parent)
{
    // FFmpeg 初始化
    av_register_all();
    avdevice_register_all();
}

CameraThread::~CameraThread()
{
}

void CameraThread::run()
{
    m_stop = false;
    if (!openCamera()) {
        qDebug() << "openCamera failed";
        return;
    }
    if (!findVideoStream()) {
        qDebug() << "findVideoStream failed";
        return;
    }
    if (!openDecoder()) {
        qDebug() << "openDecoder failed";
        return;
    }
    if (!prepareData()) {
        qDebug() << "prepareData failed";
        return;
    }
    decodeLoop();
    freeResources();
}

void CameraThread::setDeviceName(const QString &deviceName)
{
    m_deviceName = deviceName;
}

void CameraThread::stop()
{
    m_stop = true;
    qDebug()<<"CameraThread::stop";
    requestInterruption();
}

void CameraThread::setYuvQueue(YuvFrameQueue *queue) { m_queue = queue; }


bool CameraThread::openCamera()
{
    pFormatContext = avformat_alloc_context();
    if (!pFormatContext) {
        qDebug() << "avformat_alloc_context failed";
        return false;
    }

    //设置中断回调
   pFormatContext->interrupt_callback.callback = &CameraThread::interruptCallback;
   pFormatContext->interrupt_callback.opaque   = this;


    AVInputFormat *fmt = av_find_input_format("dshow");
    if (!fmt) {
        qDebug() << "av_find_input_format(\"dshow\") failed";
        return false;
    }

    QString openName = QString("video=%1").arg(m_deviceName);

    int res = avformat_open_input(&pFormatContext,openName.toUtf8().constData(),fmt,nullptr);
    if (res != 0) {
        qDebug() << "avformat_open_input failed, device =" << openName;
        return false;
    }

    res = avformat_find_stream_info(pFormatContext, nullptr);
    if (res < 0) {
        qDebug() << "avformat_find_stream_info failed";
        return false;
    }

//    qDebug() << "camera open success:" << openName;
    return true;
}

bool CameraThread::findVideoStream()
{
    videoIndex = -1;
    for (unsigned int i = 0; i < pFormatContext->nb_streams; ++i) {
        AVStream *st = pFormatContext->streams[i];
        if (st->codec->codec_type == AVMEDIA_TYPE_VIDEO) {
            videoIndex = static_cast<int>(i);
            break;
        }
    }

    if (videoIndex == -1) {
        qDebug() << "no video stream found";
        return false;
    }

//    qDebug() << "video stream index =" << videoIndex;
    return true;
}

bool CameraThread::openDecoder()
{
    pCodecContext = pFormatContext->streams[videoIndex]->codec;
    decoder = avcodec_find_decoder(pCodecContext->codec_id);
    if (!decoder) {
        qDebug() << "avcodec_find_decoder failed";
        return false;
    }

    int res = avcodec_open2(pCodecContext, decoder, nullptr);
    if (res != 0) {
        qDebug() << "avcodec_open2 failed";
        return false;
    }

//    qDebug() << "decoder open success";
    return true;
}

bool CameraThread::prepareData()
{
    pkt      = (AVPacket *)malloc(sizeof(AVPacket));
    frame    = av_frame_alloc();
    RGBFrame = av_frame_alloc();

    if (!pkt || !frame || !RGBFrame) {
        qDebug() << "alloc packet/frame failed";
        return false;
    }

    RGBFrame->width  = pCodecContext->width;
    RGBFrame->height = pCodecContext->height;
    RGBFrame->format = AV_PIX_FMT_RGB32;

    int numBytesRGB = avpicture_get_size(
        AV_PIX_FMT_RGB32,
        pCodecContext->width,
        pCodecContext->height
    );
    buffRGB = (uint8_t *)av_malloc(numBytesRGB);
    if (!buffRGB) {
        qDebug() << "av_malloc buffRGB failed";
        return false;
    }

    avpicture_fill(
        (AVPicture *)RGBFrame,
        buffRGB,
        AV_PIX_FMT_RGB32,
        pCodecContext->width,
        pCodecContext->height
    );

    pSwsContext = sws_getContext(
        pCodecContext->width,  pCodecContext->height, pCodecContext->pix_fmt,
        pCodecContext->width,  pCodecContext->height, AV_PIX_FMT_RGB32,
        SWS_BICUBIC,
        nullptr, nullptr, nullptr
    );

    if (!pSwsContext) {
        qDebug() << "sws_getContext failed";
        return false;
    }

    //准备转yuv格式的

    YUVFrame = av_frame_alloc();
        if (!YUVFrame) {
            qDebug() << "av_frame_alloc YUVFrame failed";
            return false;
        }

        YUVFrame->width  = pCodecContext->width;
        YUVFrame->height = pCodecContext->height;
        YUVFrame->format = AV_PIX_FMT_YUV420P;

        int numBytesYUV = avpicture_get_size(
            AV_PIX_FMT_YUV420P,
            pCodecContext->width,
            pCodecContext->height
        );
        buffYUV = (uint8_t *)av_malloc(numBytesYUV);
        if (!buffYUV) {
            qDebug() << "av_malloc buffYUV failed";
            return false;
        }

        yuvBufferSize = numBytesYUV;

        avpicture_fill(
            (AVPicture *)YUVFrame,
            buffYUV,
            AV_PIX_FMT_YUV420P,
            pCodecContext->width,
            pCodecContext->height
        );

        // YUV 的 sws 上下文：源是摄像头原格式，目标是 YUV420P
        pSwsContextYUV = sws_getContext(
            pCodecContext->width,  pCodecContext->height, pCodecContext->pix_fmt,
            pCodecContext->width,  pCodecContext->height, AV_PIX_FMT_YUV420P,
            SWS_BICUBIC,
            nullptr, nullptr, nullptr
        );
        if (!pSwsContextYUV) {
            qDebug() << "sws_getContext (YUV) failed";
            return false;
        }


    return true;
}

void CameraThread::decodeLoop()
{
    int got = 0;

    while (!m_stop && !isInterruptionRequested()) {
        if (av_read_frame(pFormatContext, pkt) != 0) {
            qDebug() << "camera read frame end / fail";
            break;
        }

        if (pkt->stream_index == videoIndex) {
            avcodec_decode_video2(pCodecContext, frame, &got, pkt);
            if (got) {
                sws_scale(
                    pSwsContext,
                    frame->data, frame->linesize,
                    0,
                    pCodecContext->height,
                    RGBFrame->data, RGBFrame->linesize
                );

                QImage img(
                    (uchar *)buffRGB,
                    RGBFrame->width,
                    RGBFrame->height,
                    QImage::Format_RGB32
                );
                emit frameRead(img.copy());
                if (m_queue) {
                    sws_scale(
                        pSwsContextYUV,
                        frame->data, frame->linesize,
                        0,
                        pCodecContext->height,
                        YUVFrame->data, YUVFrame->linesize
                    );

                    YuvFramePacket ypkt;
                    ypkt.width  = YUVFrame->width;
                    ypkt.height = YUVFrame->height;
                    ypkt.pts    = frame->pts;
                    ypkt.data.resize(yuvBufferSize);
                    memcpy(ypkt.data.data(), buffYUV, yuvBufferSize);

                    m_queue->push(ypkt);   //  放进队列给 RecordThread 编码
                }
            }
        }

      av_packet_unref(pkt);
    }
//    encodeh264->wirteTailer();
    qDebug()<<"CameraThread::decodeLoop()";
}

void CameraThread::freeResources()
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

    if (YUVFrame) {
        av_frame_free(&YUVFrame);
        YUVFrame = nullptr;
    }
    if (buffYUV) {
        av_free(buffYUV);
        buffYUV = nullptr;
        yuvBufferSize = 0;
    }
    if (pSwsContextYUV) {
        sws_freeContext(pSwsContextYUV);
        pSwsContextYUV = nullptr;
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

int CameraThread::interruptCallback(void *opaque)
{
    CameraThread *self = static_cast<CameraThread*>(opaque);
    if (!self) return 0;

    // 返回 1 表示“请立刻中断当前 I/O 操作”
    return (self->m_stop || self->isInterruptionRequested()) ? 1 : 0;
}

