#ifndef YUVFRAMEQUEUE_H
#define YUVFRAMEQUEUE_H

#include <QMutex>
#include <QWaitCondition>
#include <QList>
#include <QByteArray>

/**
 * @brief YuvFramePacket 单帧 YUV420P 数据
 *
 * data 字节布局为：Y + U + V（连续存储）
 */
struct YuvFramePacket
{
    int    width  = 0;
    int    height = 0;
    qint64 pts    = 0;      // 可以为空
    QByteArray data;        // size = width * height * 3 / 2
};

/**
 * @brief YuvFrameQueue 线程安全、带上限的 YUV 帧队列
 *
 * 特性：
 * - push()：若队列满则丢弃最旧帧，保证实时性
 * - pop()：若 blocking=true 则阻塞直到有帧或 stop()
 * - stop()：唤醒阻塞 pop() 并令后续 pop() 返回 false
 *
 * 用途：
 * CameraThread(生产）→ push → YuvFrameQueue → pop → RecordThread(消费)
 */
class YuvFrameQueue
{
public:
    /**
     * @brief YuvFrameQueue 构造函数
     * @param maxSize 输入：队列最大帧数（到达后 FIFO 弹出最旧）
     */
    explicit YuvFrameQueue(int maxSize = 100);

    ~YuvFrameQueue();

    /**
     * @brief push 推入一帧，如果满则丢弃最旧帧
     * @param pkt 输入：YUV 帧
     */
    void push(const YuvFramePacket &pkt);

    /**
     * @brief pop 取出一帧
     * @param out 输出：YuvFramePacket
     * @param blocking 输入：若 true，当队列为空时阻塞等待
     * @return true=取到帧，false=队列停止或非阻塞模式下为空
     */

    bool pop(YuvFramePacket &out, bool blocking = true);

    /**
     * @brief stop 停止队列，唤醒等待线程
     */
    void stop();

    bool isStopped() const;

private:
    mutable QMutex      m_mutex;
    QWaitCondition      m_notEmpty;
    QList<YuvFramePacket> m_queue;
    int                 m_maxSize;
    bool                m_stopped;
};

#endif // YUVFRAMEQUEUE_H
