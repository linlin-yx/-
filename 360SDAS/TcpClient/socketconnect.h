#ifndef SOCKETCONNECT_H
#define SOCKETCONNECT_H
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include <stdio.h>
#include <string>

class SocketConnect
{
public:
    static SocketConnect* getInstance();

    void createConnect();
    void Close();
    int getSocketfd() const;
    void setSocketfd(int value);
    bool isConnected() const;
    void setServerIP(const std::string& ip);
    void setServerPort(int port);

private:
    SocketConnect();
    ~SocketConnect();
    static SocketConnect* sc;

    // --- GC 机制 ---
    class Garbo {
    public:
        ~Garbo() {
            if (SocketConnect::sc) {
                delete SocketConnect::sc;
                SocketConnect::sc = nullptr;
            }
        }
    };
    static Garbo garbo;
    // --- GC 机制结束 ---

    struct sockaddr_in s_addr;
    int socketfd;
    int len;
    bool connected;
    std::string serverIP;
    int serverPort;
};

#endif // SOCKETCONNECT_H
