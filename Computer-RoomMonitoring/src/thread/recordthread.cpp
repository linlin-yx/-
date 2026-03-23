#include "recordthread.h"
#include <QDebug>

RecordThread::RecordThread(YuvFrameQueue *queue, QObject *parent)
    : QThread(parent)
    , m_queue(queue)
{
    encoder=new EncodeToH264();
}

RecordThread::~RecordThread()
{
    freeResources();

}

void RecordThread::stop()
{
    qDebug()<<"RecordThread::stop";
    requestInterruption();
}


void RecordThread::freeResources()
{
    if (m_yuvFrame) {
        av_frame_free(&m_yuvFrame);
        m_yuvFrame = nullptr;
    }
    if (m_buffYUV) {
        av_free(m_buffYUV);
        m_buffYUV = nullptr;
    }
    m_yuvSize = 0;
}


void RecordThread::setOutputFilePath(const QString &path)
{
    m_outputFilePath = path;
}

void RecordThread::run()
{
    m_frameIndex = 0;
    if (!m_queue) {
        qWarning() << "[RecordThread] queue is null";
        return;
    }


    bool encoderInited = false;
    if (!m_outputFilePath.isEmpty()) {
//        qDebug()<<"RecordThread::run"<<m_outputFilePath;
       encoder->setFileOutputPath(m_outputFilePath);
   }

    YuvFramePacket pkt;

    while (!isInterruptionRequested()) {

        // 如果队列停止并且为空，pop 会返回 false，说明要退出了
        if (!m_queue->pop(pkt))
        {

            break;
        }

        if (!encoderInited) {
            // 第一次拿到帧时，初始化编码器和 YUV frame
            encoder->setHY(pkt.width, pkt.height);
            encoder->prepareEncode();

            m_yuvSize = pkt.data.size();
            m_buffYUV = (uint8_t *)av_malloc(m_yuvSize);
            m_yuvFrame = av_frame_alloc();
            m_yuvFrame->width  = pkt.width;
            m_yuvFrame->height = pkt.height;
            m_yuvFrame->format = AV_PIX_FMT_YUV420P;

            // 建立 buffYUV 和 frame->data 的关系
            avpicture_fill((AVPicture *)m_yuvFrame,
                           m_buffYUV,
                           AV_PIX_FMT_YUV420P,
                           pkt.width,
                           pkt.height);

            encoderInited = true;
        }

        if (!encoderInited)
            continue;

        if (pkt.data.size() != m_yuvSize) {
            qWarning() << "[RecordThread] unexpected yuv size, skip frame";
            continue;
        }

        // 拷贝 YUV 数据到复用的 buffYUV
        memcpy(m_buffYUV, pkt.data.constData(), m_yuvSize);
        m_yuvFrame->pts = m_frameIndex;

        encoder->encodeFrame(m_yuvFrame);
        m_frameIndex++;
        // 达到最大帧数自动结束本段录像
        if (m_maxFrames > 0 && m_frameIndex >= m_maxFrames) {
            qDebug() << "[RecordThread] reach max frames ="
                     << m_maxFrames << ", stop encoding.";
            break;
        }
    }

//    qDebug() << encoderInited;

    if (encoderInited) {
        encoder->flush();
        encoder->wirteTailer();
        m_frameCount = m_frameIndex;
        qDebug()<<"av_write_trailer success"<<m_yuvFrame->pts;
        qDebug()<<"m_frameCount="<<m_frameCount;
    }

    if (m_frameCount > 0 && !m_outputFilePath.isEmpty()) {
        qDebug()<<"发送信号";
        emit segmentFinished(m_outputFilePath, m_frameCount, m_deviceId);
    }

    freeResources();

    qDebug() << "[RecordThread] exit";
}

int RecordThread::deviceId() const
{
    return m_deviceId;
}

void RecordThread::setDeviceId(int deviceId)
{
    m_deviceId = deviceId;
}

qint64 RecordThread::maxFrames() const
{
    return m_maxFrames;
}

void RecordThread::setMaxFrames(const qint64 &maxFrames)
{
    m_maxFrames = maxFrames;
}

double RecordThread::fps() const
{
    return m_fps;
}

void RecordThread::setFps(double fps)
{
    m_fps = fps;
}

qint64 RecordThread::frameCount() const
{
    return m_frameCount;
}

void RecordThread::setFrameCount(const qint64 &frameCount)
{
    m_frameCount = frameCount;
}
