#ifndef NETWORK_SERVER_H
#define NETWORK_SERVER_H

#include "server.h"
#include "logger.h"
#include <thread>
#include <atomic>
#include <vector>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#endif

class NetworkServer {
private:
    Server& redisServer;
    int port;
    int serverSocket;
    std::atomic<bool> running;
    std::vector<std::thread> clientThreads;

    void handleClient(int clientSock);

public:
    NetworkServer(Server& server, int p = 6379);
    ~NetworkServer();

    bool start();
    void stop();
};

#endif

