#ifndef CLIENT_H
#define CLIENT_H

#include "server.h"
#include <string>

class Client {
private:
    Server& server;
    void logCommand(const std::string& commandLine, const std::string& result);

public:
    Client(Server& s);
    void run();
};

#endif

