#ifndef READTHREAD_H
#define READTHREAD_H

#include <QThread>
#include <QDebug>
#include <QByteArray>
#include <unistd.h>
#include "socketconnect.h"
#include "protocol_share.h"
#include "protocol_decoder.h"

class ReadThread : public QThread
{
    Q_OBJECT
public:
    static ReadThread* getInstance();

    void run();
    void setSocketfd(int value);
    void startReading();
    void stopReading();

signals:
    // 自定义信号，用于将接收到的数据发送给UI
    void dataReceived(const QByteArray& data);
    void connectionLost();

private:
    ReadThread();
    ~ReadThread();

    static ReadThread* instance;

    // --- GC 机制 ---
    class Garbo {
    public:
        ~Garbo() {
            if (ReadThread::instance) {
                delete ReadThread::instance;
                ReadThread::instance = nullptr;
            }
        }
    };
    static Garbo garbo;
    // --- GC 机制结束 ---
    int socketfd;
    bool isRunning;
    char buf[4096];  // 接收缓冲区

    // TCP 流式缓冲区（解决粘包/半包问题）
    QByteArray m_receiveBuffer;  // 累积接收的原始字节流
};

#endif // READTHREAD_H
