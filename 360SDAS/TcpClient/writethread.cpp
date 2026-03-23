#include "writethread.h"

WriteThread* WriteThread::instance = nullptr;
WriteThread::Garbo WriteThread::garbo;

WriteThread* WriteThread::getInstance()
{
    if (instance == nullptr) {
        instance = new WriteThread();
    }
    return instance;
}

WriteThread::WriteThread()
    : socketfd(-1)
    , isRunning(false)
{
}

WriteThread::~WriteThread()
{
    stopWriting();
    wait();
    clearQueue();
}

void WriteThread::setSocketfd(int value)
{
    this->socketfd = value;
}

void WriteThread::startWriting()
{
    if (!isRunning && socketfd != -1) {
        isRunning = true;
        start();
        qDebug() << "[网络通信][信息] WriteThread 数据发送线程已启动";
    }
}

void WriteThread::stopWriting()
{
    if (isRunning) {
        isRunning = false;
        // 唤醒可能正在等待条件变量的线程
        queueCondition.wakeAll();
        // 等待线程真正退出
        this->wait();
        qDebug() << "[网络通信][信息] WriteThread 数据发送线程已停止";
    }
}

void WriteThread::clearQueue()
{
    QMutexLocker locker(&queueMutex);
    dataQueue.clear();
}

void WriteThread::sendData(const QByteArray& data)
{
    QMutexLocker locker(&queueMutex);
    dataQueue.append(data);
    queueCondition.wakeAll();
    qDebug() << "[网络通信][信息] 数据已加入发送队列，待发送大小:" << data.size() << "字节";
}

void WriteThread::sendData(const QVector<QByteArray>& packets)
{
    if (packets.isEmpty()) {
        return;
    }

    QMutexLocker locker(&queueMutex);

    // 将所有分片包加入队列（保持顺序）
    for (const QByteArray& packet : packets) {
        dataQueue.append(packet);
    }

    queueCondition.wakeAll();
    int totalSize = 0;
    for (const auto& p : packets) {
        totalSize += p.size();
    }
    qDebug() << "[网络通信][信息] 已将" << packets.size() << "个分片包加入发送队列，总大小:" << totalSize << "字节";
}

void WriteThread::run()
{
    while (isRunning && socketfd != -1) {
        QByteArray dataToSend;

        {
            QMutexLocker locker(&queueMutex);

            // 等待数据
            while (dataQueue.isEmpty() && isRunning) {
                queueCondition.wait(&queueMutex);
            }

            // 获取队首数据
            if (!dataQueue.isEmpty()) {
                dataToSend = dataQueue.takeFirst();
            } else {
                continue;
            }
        }

        // 发送数据
        if (!dataToSend.isEmpty()) {
            int bytesSent = write(socketfd, dataToSend.constData(), dataToSend.size());

            if (bytesSent > 0) {
                qDebug() << "[网络通信][信息] 数据发送成功，发送字节数:" << bytesSent;
                emit dataSent(bytesSent);

                // 处理部分发送的情况
                if (bytesSent < dataToSend.size()) {
                    // 将未发送的数据放回队列
                    QMutexLocker locker(&queueMutex);
                    dataQueue.prepend(dataToSend.mid(bytesSent));
                    qWarning() << "[网络通信][警告] 数据未完全发送，剩余" << (dataToSend.size() - bytesSent) << "字节已重新加入队列";
                }
            } else if (bytesSent == -1) {
                // 发送错误
                qWarning() << "[网络通信][错误] 数据发送失败，错误原因:" << strerror(errno);
                emit sendFailed(strerror(errno));
                break;
            }
        }
    }

    qDebug() << "[网络通信][信息] WriteThread 数据发送线程已退出";
}
