#include "network_server.h"
#include <cstring>
#include <sstream>

NetworkServer::NetworkServer(Server& server, int p)
    : redisServer(server), port(p), running(false), serverSocket(-1) {}

NetworkServer::~NetworkServer() {
    stop();
}

bool NetworkServer::start() {
#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        Logger::error("WSAStartup failed!");
        return false;
    }
#endif

    serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket < 0) {
        Logger::error("Failed to create socket");
        return false;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        Logger::error("Failed to bind to port " + std::to_string(port));
#ifdef _WIN32
        closesocket(serverSocket);
        WSACleanup();
#else
        close(serverSocket);
#endif
        return false;
    }

    if (listen(serverSocket, 5) < 0) {
        Logger::error("Failed to listen on port " + std::to_string(port));
#ifdef _WIN32
        closesocket(serverSocket);
        WSACleanup();
#else
        close(serverSocket);
#endif
        return false;
    }

    running = true;
    Logger::success("Network server started on port " + std::to_string(port));

    std::thread([this]() {
        while (running) {
            sockaddr_in clientAddr{};
#ifdef _WIN32
            int len = sizeof(clientAddr);
#else
            socklen_t len = sizeof(clientAddr);
#endif
            int clientSock = accept(serverSocket, (struct sockaddr*)&clientAddr, &len);
            if (clientSock < 0) continue;
            clientThreads.emplace_back(&NetworkServer::handleClient, this, clientSock);
        }
    }).detach();

    return true;
}

void NetworkServer::handleClient(int clientSock) {
    char buffer[1024];
    std::string inputBuffer;
    std::string welcome = "Welcome to MiniRedis (network mode)\r\n";
#ifdef _WIN32
    send(clientSock, welcome.c_str(), (int)welcome.size(), 0);
#else
    send(clientSock, welcome.c_str(), welcome.size(), 0);
#endif

    while (running) {
        memset(buffer, 0, sizeof(buffer));
#ifdef _WIN32
        int bytes = recv(clientSock, buffer, sizeof(buffer) - 1, 0);
#else
        int bytes = recv(clientSock, buffer, sizeof(buffer) - 1, 0);
#endif
        if (bytes <= 0) break;

        inputBuffer.append(buffer, bytes);

        // Check for full command (ends with newline)
        size_t pos;
        while ((pos = inputBuffer.find('\n')) != std::string::npos) {
            std::string line = inputBuffer.substr(0, pos);
            inputBuffer.erase(0, pos + 1);

            // Trim \r
            if (!line.empty() && line.back() == '\r')
                line.pop_back();

            if (line.empty())
                continue;

            std::istringstream iss(line);
            std::string cmd, key, value;
            iss >> cmd >> key;
            std::getline(iss, value);
            if (!value.empty() && value[0] == ' ') value.erase(0, 1);

            std::string result = redisServer.processCommand(cmd, key, value);
            result += "\r\n";

#ifdef _WIN32
            send(clientSock, result.c_str(), (int)result.size(), 0);
#else
            send(clientSock, result.c_str(), result.size(), 0);
#endif

            if (cmd == "EXIT" || cmd == "QUIT") {
                closesocket(clientSock);
                Logger::info("Client exited.");
                return;
            }
        }
    }

#ifdef _WIN32
    closesocket(clientSock);
#else
    close(clientSock);
#endif
    Logger::info("Client disconnected.");
}

void NetworkServer::stop() {
    running = false;
#ifdef _WIN32
    closesocket(serverSocket);
    WSACleanup();
#else
    close(serverSocket);
#endif
    Logger::warn("Network server stopped.");
}

