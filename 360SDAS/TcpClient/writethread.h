#ifndef WRITETHREAD_H
#define WRITETHREAD_H

#include <QThread>
#include <QByteArray>
#include <QDebug>
#include <QMutex>
#include <QWaitCondition>
#include <QVector>
#include <unistd.h>
#include <string.h>

class WriteThread : public QThread
{
    Q_OBJECT
public:
    static WriteThread* getInstance();

    void run();
    // 发送单个数据包
    void sendData(const QByteArray& data);
    // 发送多个数据包（用于分片）
    void sendData(const QVector<QByteArray>& packets);
    void setSocketfd(int value);
    void startWriting();
    void stopWriting();
    void clearQueue();

signals:
    void dataSent(int bytes);
    void sendFailed(const QString& error);

private:
    WriteThread();
    ~WriteThread();

    static WriteThread* instance;

    // --- GC 机制 ---
    class Garbo {
    public:
        ~Garbo() {
            if (WriteThread::instance) {
                delete WriteThread::instance;
                WriteThread::instance = nullptr;
            }
        }
    };
    static Garbo garbo;
    // --- GC 机制结束 ---
    int socketfd;
    bool isRunning;
    QList<QByteArray> dataQueue;  // 数据发送队列
    QMutex queueMutex;           // 队列互斥锁
    QWaitCondition queueCondition; // 队列条件变量
};

#endif // WRITETHREAD_H
