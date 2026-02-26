#include "server.h"
#include "logger.h"
#include <fstream>
#include <sstream>
#include <ctime>

Server::Server()
    : running(true),
      handler(store, lists, expiry, this)
{
    Logger::info("Server constructor started");
    loadFromFile();
    Logger::success("Data loaded successfully from file");

    // Start background cleaner
    cleanerThread = std::thread(&Server::cleanerLoop, this);
    Logger::info("Cleaner thread started");

    // Start background auto-save
    autoSaveThread = std::thread(&Server::autoSaveLoop, this);
    Logger::info("Auto-save thread started");
}

Server::~Server() {
    running = false;

    if (cleanerThread.joinable()) cleanerThread.join();
    if (autoSaveThread.joinable()) autoSaveThread.join();

    saveToFile();
    Logger::success("Server shutting down and data saved");
}

void Server::cleanerLoop() {
    Logger::debug("CleanerLoop entered");
    while (running) {
        cleanupExpiredKeys();
        std::this_thread::sleep_for(std::chrono::seconds(2));
    }
}

void Server::autoSaveLoop() {
    Logger::debug("AutoSaveLoop entered");

    while (running) {
        Logger::info("Auto-saving data...");
        saveToFile();  // <-- handles locking internally, so don't lock here
        Logger::success("Data saved successfully in auto-save loop");

        // Sleep for configured interval
        if (autoSaveInterval > 0)
            std::this_thread::sleep_for(std::chrono::seconds(autoSaveInterval));
        else
            std::this_thread::sleep_for(std::chrono::seconds(5)); // fallback
    }
}


void Server::cleanupExpiredKeys() {
    std::lock_guard<std::mutex> lock(mtx);
    auto now = std::chrono::steady_clock::now();
    for (auto it = expiry.begin(); it != expiry.end();) {
        if (now >= it->second) {
            Logger::warn("Expired key removed: " + it->first);
            store.erase(it->first);
            it = expiry.erase(it);
        } else {
            ++it;
        }
    }
}

void Server::saveToFile() {
    std::lock_guard<std::mutex> lock(mtx);

    std::string tempFile = "mini_redis_data.tmp";
    std::ofstream out(tempFile, std::ios::trunc);
    if (!out.is_open()) {
        Logger::error("Failed to open temporary file for saving data.");
        return;
    }

    for (const auto &p : store)
        out << "S " << p.first << " " << p.second << "\n";

    for (const auto &p : lists) {
        out << "L " << p.first << " " << p.second.size();
        for (const auto &v : p.second)
            out << " " << v;
        out << "\n";
    }

    out.close();

#ifdef _WIN32
    // On Windows, std::rename() fails if the file exists — so we delete it first
    std::remove(filename.c_str());
#endif

    if (std::rename(tempFile.c_str(), filename.c_str()) == 0)
        Logger::success("Data safely saved to " + filename);
    else
        Logger::error("Failed to rename temp file to " + filename);
}


void Server::loadFromFile() {
    std::lock_guard<std::mutex> lock(mtx);

    std::ifstream in(filename);
    if (!in.is_open()) {
        Logger::warn("No data file found — starting fresh.");
        return;
    }

    std::string type;
    int lineCount = 0, skipped = 0;

    while (in >> type) {
        ++lineCount;
        if (type == "S") {
            std::string key, val;
            if (!(in >> key >> val)) { skipped++; continue; }
            store[key] = val;
        } else if (type == "L") {
            std::string key;
            int n;
            if (!(in >> key >> n)) { skipped++; continue; }
            std::vector<std::string> vals;
            for (int i = 0; i < n; ++i) {
                std::string v;
                if (!(in >> v)) break;
                vals.push_back(v);
            }
            lists[key] = vals;
        } else {
            skipped++;
            std::string rest;
            std::getline(in, rest);
        }
    }

    in.close();

    if (skipped > 0)
        Logger::warn("Skipped " + std::to_string(skipped) + " corrupted entries during load.");

    Logger::success("Data loaded successfully from file. Entries: " + std::to_string(lineCount - skipped));
}


	void Server::setAutoSaveInterval(int seconds) {
	    std::lock_guard<std::mutex> lock(mtx);
	    autoSaveInterval = seconds;
	    Logger::success("Auto-save interval updated to " + std::to_string(seconds) + " seconds.");
	}
	
	void Server::disableAutoSave() {
	    std::lock_guard<std::mutex> lock(mtx);
	    autoSaveInterval = 0;
	    Logger::warn("Auto-save disabled.");
	}
	
	int Server::getAutoSaveInterval() {
	    std::lock_guard<std::mutex> lock(mtx);
	    return autoSaveInterval;
	}

	std::string Server::processCommand(const std::string& command,
	                                   const std::string& key,
	                                   const std::string& value)
	{
	    return handler.execute(command, key, value);
	}

