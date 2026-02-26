#ifndef COMMAND_HANDLER_H
#define COMMAND_HANDLER_H

#include <string>
#include <unordered_map>
#include <vector>
#include <chrono>

// Forward declare Server so we can hold a pointer
class Server;

class CommandHandler {
private:
    std::unordered_map<std::string, std::string>& store;
    std::unordered_map<std::string, std::vector<std::string>>& lists;
    std::unordered_map<std::string, std::chrono::steady_clock::time_point>& expiry;
    Server* server;  // to call save/load functions

    std::string showHelp() const;

public:
    CommandHandler(
        std::unordered_map<std::string, std::string>& db,
        std::unordered_map<std::string, std::vector<std::string>>& lst,
        std::unordered_map<std::string, std::chrono::steady_clock::time_point>& exp,
        Server* srv = nullptr
    );

    std::string execute(const std::string& command, const std::string& key = "", const std::string& value = "");
};

#endif

