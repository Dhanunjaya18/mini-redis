#include "server.h"
#include "client.h"
#include "network_server.h"
#include "logger.h"
#include <iostream>

int main() {
    Logger::info("Starting mini_redis...");

    Server server;

    std::cout << "Choose mode:\n"
              << "1. Local CLI mode\n"
              << "2. Network mode (Redis-style)\n"
              << "> ";

    int choice;
    std::cin >> choice;
    std::cin.ignore();

    if (choice == 1) {
        Client client(server);
        client.run();
    } else if (choice == 2) {
        NetworkServer net(server, 6379);
        if (net.start()) {
            Logger::info("MiniRedis is now running on port 6379.");
            std::cout << "You can connect via: telnet 127.0.0.1 6379\n";
            while (true) std::this_thread::sleep_for(std::chrono::seconds(5));
        }
    }

    return 0;
}

