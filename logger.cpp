#include "logger.h"

std::mutex Logger::logMutex;
std::ofstream Logger::logFile;

std::string Logger::currentTime() {
    auto now = std::chrono::system_clock::now();
    std::time_t time = std::chrono::system_clock::to_time_t(now);
    char buffer[30];
#ifdef _WIN32
    ctime_s(buffer, sizeof(buffer), &time);
#else
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", std::localtime(&time));
#endif
    std::string str(buffer);
    if (!str.empty() && str.back() == '\n') str.pop_back();
    return str;
}

void Logger::init(const std::string& filename) {
    std::lock_guard<std::mutex> lock(logMutex);
    if (!logFile.is_open()) {
        logFile.open(filename, std::ios::app);
        if (logFile.is_open()) {
            logFile << "===== Logger Initialized at " << currentTime() << " =====\n";
        }
    }
}

void Logger::info(const std::string& msg) {
    std::lock_guard<std::mutex> lock(logMutex);
    std::cout << "[INFO] " << msg << std::endl;
    if (logFile.is_open()) logFile << "[INFO] " << currentTime() << " - " << msg << "\n";
}

void Logger::warn(const std::string& msg) {
    std::lock_guard<std::mutex> lock(logMutex);
    std::cout << "[WARN] " << msg << std::endl;
    if (logFile.is_open()) logFile << "[WARN] " << currentTime() << " - " << msg << "\n";
}

void Logger::error(const std::string& msg) {
    std::lock_guard<std::mutex> lock(logMutex);
    std::cerr << "[ERROR] " << msg << std::endl;
    if (logFile.is_open()) logFile << "[ERROR] " << currentTime() << " - " << msg << "\n";
}

void Logger::success(const std::string& msg) {
    std::lock_guard<std::mutex> lock(logMutex);
    std::cout << "[SUCCESS] " << msg << std::endl;
    if (logFile.is_open()) logFile << "[SUCCESS] " << currentTime() << " - " << msg << "\n";
}

void Logger::debug(const std::string& msg) {
    std::lock_guard<std::mutex> lock(logMutex);
    std::cout << "[DEBUG] " << msg << std::endl;
    if (logFile.is_open()) logFile << "[DEBUG] " << currentTime() << " - " << msg << "\n";
}

void Logger::close() {
    std::lock_guard<std::mutex> lock(logMutex);
    if (logFile.is_open()) {
        logFile << "===== Logger Closed at " << currentTime() << " =====\n\n";
        logFile.close();
    }
}

