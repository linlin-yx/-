#include "socketconnect.h"
#include <string>
#include <sys/select.h>
#include <fcntl.h>
#include <errno.h>
#include <QDebug>

SocketConnect* SocketConnect::sc = nullptr;
SocketConnect::Garbo SocketConnect::garbo;

SocketConnect* SocketConnect::getInstance()
{
    if(SocketConnect::sc == nullptr){
        SocketConnect::sc = new SocketConnect();
    }
    return SocketConnect::sc;
}

SocketConnect::SocketConnect()
{
    this->socketfd = socket(AF_INET, SOCK_STREAM, 0);
    this->len = sizeof(s_addr);
    this->connected = false;
    this->serverIP = "192.168.187.132";
    this->serverPort = 10001;
}

void SocketConnect::createConnect()
{
    if(socketfd == -1){
        qWarning() << "[网络通信][错误] Socket创建失败";
        connected = false;
        return;
    }

    //协议族用ipv4
    s_addr.sin_family = AF_INET;
    //绑定ip地址 客户端开发 绑定的ip地址为服务器的ip地址
    s_addr.sin_addr.s_addr = inet_addr(serverIP.c_str());
    //绑定端口号 与服务器一致
    s_addr.sin_port = htons(serverPort);
    len = sizeof(s_addr);

    qDebug() << "[网络通信][信息] 正在连接服务器" << serverIP.c_str() << ":" << serverPort << "...";

    // 将 socket 设置为非阻塞模式
    int flags = fcntl(socketfd, F_GETFL, 0);
    if (flags == -1) {
        qWarning() << "[网络通信][错误] 设置非阻塞模式失败 (F_GETFL)，错误:" << strerror(errno);
        connected = false;
        return;
    }

    if (fcntl(socketfd, F_SETFL, flags | O_NONBLOCK) == -1) {
        qWarning() << "[网络通信][错误] 设置非阻塞模式失败 (F_SETFL)，错误:" << strerror(errno);
        connected = false;
        return;
    }

    // 尝试连接
    int result = connect(socketfd, (const struct sockaddr*)(&s_addr), len);

    if (result == 0) {
        // 连接成功（通常不会在非阻塞模式下立即成功）
        connected = true;
        // 恢复为阻塞模式
        fcntl(socketfd, F_SETFL, flags);
        qDebug() << "[网络通信][信息] 连接服务器成功 (即时返回)";
        return;
    }

    if (errno == EINPROGRESS) {
        // 连接正在进行中，使用 select 等待连接完成或超时
        fd_set writefds;
        FD_ZERO(&writefds);
        FD_SET(socketfd, &writefds);

        struct timeval timeout;
        timeout.tv_sec = 2;  // 超时时间：2秒
        timeout.tv_usec = 0;

        result = select(socketfd + 1, NULL, &writefds, NULL, &timeout);

        if (result == -1) {
            qWarning() << "[网络通信][错误] select调用失败，错误:" << strerror(errno);
            connected = false;
            // 恢复为阻塞模式
            fcntl(socketfd, F_SETFL, flags);
            return;
        } else if (result == 0) {
            // 超时
            qWarning() << "[网络通信][错误] 连接服务器超时 (2秒)";
            connected = false;
            // 恢复为阻塞模式
            fcntl(socketfd, F_SETFL, flags);
            return;
        } else {
            // 检查连接是否成功
            int error = 0;
            socklen_t len = sizeof(error);
            if (getsockopt(socketfd, SOL_SOCKET, SO_ERROR, &error, &len) == -1) {
                qWarning() << "[网络通信][错误] 获取socket选项失败，错误:" << strerror(errno);
                connected = false;
                // 恢复为阻塞模式
                fcntl(socketfd, F_SETFL, flags);
                return;
            }

            if (error == 0) {
                // 连接成功
                connected = true;
                // 恢复为阻塞模式
                fcntl(socketfd, F_SETFL, flags);
                qDebug() << "[网络通信][信息] 连接服务器成功";
                return;
            } else {
                // 连接失败
                qWarning() << "[网络通信][错误] 连接服务器失败，错误代码:" << error;
                connected = false;
                // 恢复为阻塞模式
                fcntl(socketfd, F_SETFL, flags);
                return;
            }
        }
    } else {
        // 连接立即失败
        qWarning() << "[网络通信][错误] 连接服务器失败，错误:" << strerror(errno);
        connected = false;
        // 恢复为阻塞模式
        fcntl(socketfd, F_SETFL, flags);
        return;
    }
}

void SocketConnect::Close()
{
    if(socketfd != -1){
        // 1. 如果 ReadThread 没调用 shutdown，这里调一次是保险的
        // 2. 如果已经调过了，这里调一次也无妨
        ::shutdown(socketfd, SHUT_RDWR);
        
        // 3. 真正释放 FD，这是 SocketConnect 的核心职责
        ::close(socketfd);
        socketfd = -1; 
    }
}

int SocketConnect::getSocketfd() const
{
    return this->socketfd;
}

void SocketConnect::setSocketfd(int value)
{
    this->socketfd = value;
}

bool SocketConnect::isConnected() const
{
    return connected;
}

void SocketConnect::setServerIP(const std::string& ip)
{
    this->serverIP = ip;
}

void SocketConnect::setServerPort(int port)
{
    this->serverPort = port;
}

SocketConnect::~SocketConnect()
{
    Close();
}
