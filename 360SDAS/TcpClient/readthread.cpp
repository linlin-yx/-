#include "readthread.h"
#include <string.h>

ReadThread* ReadThread::instance = nullptr;
ReadThread::Garbo ReadThread::garbo;

ReadThread* ReadThread::getInstance()
{
    if (instance == nullptr) {
        instance = new ReadThread();
    }
    return instance;
}

ReadThread::ReadThread()
    : socketfd(-1)
    , isRunning(false)
{
    memset(buf, 0, sizeof(buf));
}

ReadThread::~ReadThread()
{
    stopReading();
    wait();
}

void ReadThread::setSocketfd(int value)
{
    this->socketfd = value;
}

void ReadThread::startReading()
{
    if (!isRunning && socketfd != -1) {
        isRunning = true;
        start();
        qDebug() << "[网络通信][信息] ReadThread 数据接收线程已启动";
    }
}

void ReadThread::stopReading()
{
    if (isRunning) {
        // 1. 设置标志位（告诉线程：醒来后不用再循环了）
        isRunning = false;

        // 2. 核心：打破内核阻塞
        // 发送 SHUT_RDWR 会让内核立刻中断 read()
        // 此时 read() 会立刻返回 0 (EOF) 或 -1
        if (socketfd != -1) {
            ::shutdown(socketfd, SHUT_RDWR);
        }

        // 3. 清空缓冲区
        m_receiveBuffer.clear();

        // 4. 同步等待
        // 既然 read() 已经返回了，run() 就会立刻运行到循环结尾并退出
        // 此时 wait() 会瞬间完成，不会卡住 UI
        this->wait();

        qDebug() << "[网络通信][信息] ReadThread 数据接收线程已正常停止";
    }
}

void ReadThread::run()
{
    int res = 0;

    while (isRunning && socketfd != -1) {
        // 读取数据
        res = read(socketfd, buf, sizeof(buf));

        if (res > 0) {
            // 追加数据到流式缓冲区
            m_receiveBuffer.append(buf, res);

            // 循环解析缓冲区中的所有完整包
            while (m_receiveBuffer.size() >= static_cast<int>(ProtocolShared::kPacketHeaderSize)) {
                // 寻找包头（对齐）
                uint16_t magicHead = ProtocolDecoder::networkToHost16(
                    *reinterpret_cast<const uint16_t*>(m_receiveBuffer.constData())
                );

                if (magicHead != ProtocolShared::kMagicHead) {
                    // Magic head 无效，可能是数据错位
                    qWarning() << "[网络通信][调试] Magic head 无效，实际:" << hex << magicHead
                               << "期望:" << ProtocolShared::kMagicHead;

                    // 在缓冲区中查找正确的 magic head
                    int offset = -1;
                    for (int i = 1; i < m_receiveBuffer.size() - 1; ++i) {
                        uint16_t check = ProtocolDecoder::networkToHost16(
                            *reinterpret_cast<const uint16_t*>(m_receiveBuffer.constData() + i)
                        );
                        if (check == ProtocolShared::kMagicHead) {
                            offset = i;
                            break;
                        }
                    }

                    if (offset >= 0) {
                        qDebug() << "[网络通信][调试] 在 offset=" << offset << "找到正确的 magic head，丢弃" << offset << "字节";
                        m_receiveBuffer.remove(0, offset);
                        continue;
                    } else {
                        // 找不到正确的 magic head，清空缓冲区
                        qWarning() << "[网络通信][错误] 找不到有效包头，清空缓冲区";
                        m_receiveBuffer.clear();
                        break;
                    }
                }

                // 解析包头获取包大小
                uint16_t packetSize = ProtocolDecoder::networkToHost16(
                    *reinterpret_cast<const uint16_t*>(m_receiveBuffer.constData() + 2)
                );

                // 检查缓冲区是否包含完整包
                if (m_receiveBuffer.size() < static_cast<int>(packetSize)) {
                    break; // 等待更多数据
                }

                // 有完整包了，提取并发射
                QByteArray packetData = m_receiveBuffer.left(packetSize);
                m_receiveBuffer.remove(0, packetSize);

                qDebug() << "[网络通信][调试] 提取完整包，大小:" << packetSize << "字节，缓冲区剩余:" << m_receiveBuffer.size() << "字节";

                emit dataReceived(packetData);

                // 继续循环，处理缓冲区中的下一个包
            }
        } else if (res == 0) {
            // 连接关闭
            qWarning() << "[网络通信][错误] 服务器主动关闭连接";
            emit connectionLost();
            break;
        } else {
            // 读取错误
            qWarning() << "[网络通信][错误] 读取数据失败，错误原因:" << strerror(errno);
            emit connectionLost();
            break;
        }

        // 清空缓冲区
        memset(buf, 0, sizeof(buf));
    }

    qDebug() << "[网络通信][信息] ReadThread 数据接收线程已退出";
}
