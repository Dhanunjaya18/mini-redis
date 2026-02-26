#include "command_handler.h"
#include "server.h"
#include "logger.h"

#include <sstream>
#include <algorithm>
#include <iostream>

CommandHandler::CommandHandler(
    std::unordered_map<std::string, std::string>& db,
    std::unordered_map<std::string, std::vector<std::string>>& lst,
    std::unordered_map<std::string, std::chrono::steady_clock::time_point>& exp,
    Server* srv
) : store(db), lists(lst), expiry(exp), server(srv) {}

// Helper: Convert string to uppercase
static std::string up(const std::string &s) {
    std::string r = s;
    std::transform(r.begin(), r.end(), r.begin(), ::toupper);
    return r;
}

// HELP command text
std::string CommandHandler::showHelp() const {
    std::ostringstream out;
    out << "\033[36mAvailable Commands:\033[0m\n"
        << "  \033[33mSET key value\033[0m      - Store a string value\n"
        << "  \033[33mGET key\033[0m            - Retrieve string value\n"
        << "  \033[33mDEL key\033[0m            - Delete a key (any type)\n"
        << "  \033[33mEXISTS key\033[0m         - Check if key exists\n"
        << "  \033[33mTYPE key\033[0m           - Return key type\n"
        << "  \033[33mEXPIRE key seconds\033[0m - Set key expiry\n"
        << "  \033[33mTTL key\033[0m            - Get remaining time-to-live\n"
        << "  \033[33mLPUSH key val\033[0m      - Push value to front of list\n"
        << "  \033[33mRPUSH key val\033[0m      - Push value to back of list\n"
        << "  \033[33mLPOP key\033[0m           - Pop value from front\n"
        << "  \033[33mRPOP key\033[0m           - Pop value from back\n"
        << "  \033[33mLRANGE key start end\033[0m - Get elements in range\n"
        << "  \033[33mSAVE\033[0m               - Manually save all data\n"
        << "  \033[33mLOAD\033[0m               - Reload data from disk\n"
        << "  \033[33mCLEAR\033[0m              - Delete all keys\n"
        << "  \033[33mHELP\033[0m               - Show this help menu\n"
        << "  \033[33mEXIT\033[0m / \033[33mQUIT\033[0m - Close Mini Redis\n";
    return out.str();
}

std::string CommandHandler::execute(const std::string& command, const std::string& key, const std::string& value) {
    std::string cmd = up(command);
    std::ostringstream out;

    Logger::info("Executing command: " + cmd + (key.empty() ? "" : " " + key));

    // ---------- HELP ----------
    if (cmd == "HELP") {
        return showHelp();
    }

    // ---------- SAVE / LOAD ----------
	if (cmd == "SAVE") {
	    std::thread([this]() {
	        server->saveToFile();
	        Logger::success("Background SAVE completed successfully");
	    }).detach();
	    return "Saving in background...";
	}

    if (cmd == "LOAD") {
        if (server) server->loadFromFile();
        return "Data loaded successfully from disk.";
    }

    // ---------- STRING COMMANDS ----------
    if (cmd == "SET") {
        if (key.empty() || value.empty()) return "ERROR: Usage: SET key value";
        store[key] = value;
        expiry.erase(key);
        Logger::success("SET " + key + " -> " + value);
        return "OK";
    }

    if (cmd == "GET") {
        if (key.empty()) return "ERROR: Usage: GET key";
        auto it = store.find(key);
        return (it != store.end()) ? it->second : "(nil)";
    }
//	if (cmd == "AUTOSAVE") {
//    	if (key.empty()) return "Usage: AUTOSAVE <seconds>";
//    	try {
//        	int secs = std::stoi(key);
//        	server->setAutoSaveInterval(secs);
//        	return "Auto-save interval updated.";
//    	} catch (...) {
//        	return "Invalid number format for AUTOSAVE.";
//    	}
//	}
// ---------- AUTOSAVE ----------
	if (cmd == "AUTOSAVE") {
	    if (key.empty())
	        return "Usage: AUTOSAVE <seconds | OFF>";
	
	    std::string arg = key;
	    for (auto &ch : arg) ch = toupper(ch);  // Normalize to uppercase
	
	    // Handle OFF case first
	    if (arg == "OFF") {
	        server->disableAutoSave();
	        Logger::warn("Auto-save disabled.");
	        return "Auto-save disabled.";
	    }
	
	    // Otherwise handle numeric case
	    try {
	        int secs = std::stoi(arg);
	        if (secs < 5)
	            return "Minimum auto-save interval is 5 seconds.";
	        server->setAutoSaveInterval(secs);
	        return "Auto-save interval updated.";
	    } catch (...) {
	        return "Invalid number format for AUTOSAVE.";
	    }
	}

	// ---------- CONFIG ----------
	if (cmd == "CONFIG" && up(key) == "GET" && up(value) == "AUTOSAVE") {
	    int interval = server->getAutoSaveInterval();
	    if (interval <= 0)
	        return "Auto-save is currently OFF.";
	    return "Auto-save interval: " + std::to_string(interval) + " seconds.";
	}

    if (cmd == "DEL") {
        if (key.empty()) return "ERROR: Usage: DEL key";
        size_t erased = store.erase(key);
        lists.erase(key);
        expiry.erase(key);
        Logger::warn("Deleted key: " + key);
        return erased ? "Deleted" : "Key not found";
    }

    if (cmd == "EXISTS") {
        if (key.empty()) return "ERROR: Usage: EXISTS key";
        return (store.count(key) || lists.count(key)) ? "1" : "0";
    }

    if (cmd == "TYPE") {
        if (key.empty()) return "ERROR: Usage: TYPE key";
        if (store.count(key)) return "string";
        if (lists.count(key)) return "list";
        return "none";
    }

    // ---------- EXPIRE / TTL ----------
    if (cmd == "EXPIRE") {
        if (key.empty() || value.empty()) return "ERROR: Usage: EXPIRE key seconds";
        if (!store.count(key) && !lists.count(key)) return "Key not found";
        int seconds = 0;
        try { seconds = std::stoi(value); } catch(...) { return "ERROR: Invalid seconds"; }
        expiry[key] = std::chrono::steady_clock::now() + std::chrono::seconds(seconds);
        Logger::info("Expiry set for " + key + ": " + std::to_string(seconds) + "s");
        return "Expiry set for " + std::to_string(seconds) + " seconds";
    }

    if (cmd == "TTL") {
        if (key.empty()) return "ERROR: Usage: TTL key";
        auto it = expiry.find(key);
        if (it == expiry.end()) return "No TTL";
        auto now = std::chrono::steady_clock::now();
        if (now >= it->second) {
            store.erase(key);
            lists.erase(key);
            expiry.erase(it);
            return "-1";
        }
        auto remaining = std::chrono::duration_cast<std::chrono::seconds>(it->second - now).count();
        if (remaining < 1) remaining = 1;
        return std::to_string(remaining);
    }

    // ---------- LIST COMMANDS ----------
    if (cmd == "LPUSH") {
        if (key.empty() || value.empty()) return "ERROR: Usage: LPUSH key value";
        lists[key].insert(lists[key].begin(), value);
        expiry.erase(key);
        return "OK";
    }

    if (cmd == "RPUSH") {
        if (key.empty() || value.empty()) return "ERROR: Usage: RPUSH key value";
        lists[key].push_back(value);
        expiry.erase(key);
        return "OK";
    }

    if (cmd == "LPOP") {
        if (key.empty()) return "ERROR: Usage: LPOP key";
        auto it = lists.find(key);
        if (it == lists.end() || it->second.empty()) return "(nil)";
        std::string v = it->second.front();
        it->second.erase(it->second.begin());
        return v;
    }

    if (cmd == "RPOP") {
        if (key.empty()) return "ERROR: Usage: RPOP key";
        auto it = lists.find(key);
        if (it == lists.end() || it->second.empty()) return "(nil)";
        std::string v = it->second.back();
        it->second.pop_back();
        return v;
    }

    if (cmd == "LRANGE") {
        if (key.empty()) return "ERROR: Usage: LRANGE key start end";
        std::istringstream iss(value);
        int start, end;
        if (!(iss >> start >> end)) return "ERROR: Invalid start/end";
        auto it = lists.find(key);
        if (it == lists.end()) return "(empty list)";
        const auto &lst = it->second;
        int n = (int)lst.size();
        if (n == 0) return "(empty list)";
        if (start < 0) start = n + start;
        if (end < 0) end = n + end;
        if (start < 0) start = 0;
        if (end >= n) end = n - 1;
        if (start > end) return "(empty range)";
        for (int i = start; i <= end; ++i) {
            out << lst[i];
            if (i < end) out << " ";
        }
        return out.str();
    }

    // ---------- UTILITY ----------
    if (cmd == "CLEAR") {
        store.clear();
        lists.clear();
        expiry.clear();
        Logger::warn("All keys cleared");
        return "All keys cleared";
    }
	if (cmd == "MEMINFO") {
	    size_t totalKeys = store.size() + lists.size();
	    size_t totalStrings = store.size();
	    size_t totalLists = lists.size();
	    size_t memoryEstimate = 0;
	
	    for (const auto &p : store)
	        memoryEstimate += p.first.size() + p.second.size();
	
	    for (const auto &p : lists) {
	        for (const auto &v : p.second)
	            memoryEstimate += v.size() + p.first.size();
	    }
	
	    std::ostringstream info;
	    info << "Keys: " << totalKeys
	         << " (Strings: " << totalStrings << ", Lists: " << totalLists << ")\n"
	         << "Approx. memory used: " << memoryEstimate << " bytes";
	
	    return info.str();
	}

    // ---------- UNKNOWN ----------
    return "ERROR: Unknown command — type HELP to see available commands.";
}

