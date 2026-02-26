#ifndef LOGGER_H
#define LOGGER_H

#include <iostream>
#include <fstream>
#include <string>
#include <mutex>
#include <chrono>
#include <ctime>

class Logger {
private:
    static std::mutex logMutex;
    static std::ofstream logFile;

    static std::string currentTime();

public:
    static void init(const std::string& filename = "mini_redis_log.txt");

    static void info(const std::string& msg);
    static void warn(const std::string& msg);
    static void error(const std::string& msg);
    static void success(const std::string& msg);
    static void debug(const std::string& msg);

    static void close();
};

#endif

