#include "yuvframequeue.h"


YuvFrameQueue::YuvFrameQueue(int maxSize)
    : m_maxSize(maxSize)
    , m_stopped(false)
{}

YuvFrameQueue::~YuvFrameQueue()
{

}

void YuvFrameQueue::push(const YuvFramePacket &pkt)
{
    QMutexLocker locker(&m_mutex);
    if (m_queue.size() >= m_maxSize) {
        // 队列满了，丢掉最旧的一帧，避免延迟越来越大
        m_queue.pop_front();
    }
    m_queue.push_back(pkt);
    m_notEmpty.wakeOne();
}

bool YuvFrameQueue::pop(YuvFramePacket &out, bool blocking)
{
    QMutexLocker locker(&m_mutex);
    while (m_queue.isEmpty()) {
        if (m_stopped)      // 已经停止且队列空，直接返回 false
            return false;
        if (!blocking)
            return false;
        m_notEmpty.wait(&m_mutex);
    }
    out = m_queue.front();
    m_queue.pop_front();
    return true;
}

void YuvFrameQueue::stop()
{
    QMutexLocker locker(&m_mutex);
    m_stopped = true;
    m_notEmpty.wakeAll();
}

bool YuvFrameQueue::isStopped() const
{
    QMutexLocker locker(&m_mutex);
    return m_stopped;
}
