#include <iostream>
#include <sstream>
#include "client.h"
#include "logger.h"

Client::Client(Server& srv) : server(srv) {}

void Client::run() {
    Logger::init();
    std::cout << "Welcome to mini_redis!\n";
    std::cout << "Type commands (SET, GET, DEL, EXISTS, TYPE, EXPIRE, TTL, LPUSH, RPUSH, LPOP, RPOP, LRANGE, SAVE, CLEAR, HELP, EXIT)\n\n";

    std::string input;
    while (true) {
        std::cout << "redis> ";
        if (!std::getline(std::cin, input)) break;

        if (input.empty()) continue;

        if (input == "EXIT") {
            Logger::info("User requested exit");
            break;
        }

        std::istringstream iss(input);
        std::string cmd, key, value;
        iss >> cmd >> key >> value;

        Logger::info("Executing command: " + cmd + " " + key + " " + value);
        std::string response = server.processCommand(cmd, key, value);
        std::cout << response << std::endl;
    }

    Logger::success("Client session ended");
    Logger::close();
}

