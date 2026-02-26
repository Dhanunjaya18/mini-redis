#ifndef SERVER_H
#define SERVER_H

#include <iostream>
#include <unordered_map>
#include <vector>
#include <string>
#include <chrono>
#include <thread>
#include <mutex>
#include <atomic>

#include "command_handler.h"

class Server {
private:
    // Data stores
    std::unordered_map<std::string, std::string> store;
    std::unordered_map<std::string, std::vector<std::string>> lists;
    std::unordered_map<std::string, std::chrono::steady_clock::time_point> expiry;

    // Threading
    std::mutex mtx;
    std::atomic<bool> running;
    std::thread cleanerThread;
    std::thread autoSaveThread;
	std::atomic<int> autoSaveInterval{30}; // default every 30 seconds
	

    // Persistence files
    std::string filename = "mini_redis_data.txt";

    // Command handler
    CommandHandler handler;

    // Internal methods
    void cleanerLoop();
    void autoSaveLoop();
    void logMessage(const std::string& msg);

public:
    Server();
    ~Server();

    // Core API
    std::string processCommand(const std::string& command,
                               const std::string& key = "",
                               const std::string& value = "");

    // Persistence
    void saveToFile();
    void loadFromFile();

    // Background helpers
    void cleanupExpiredKeys();
    void setAutoSaveInterval(int seconds);
	void disableAutoSave();
	int getAutoSaveInterval();


};

#endif

