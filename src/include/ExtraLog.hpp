#pragma once
#include <fstream>
#include <chrono>
#include <iomanip>

// g++ -c ExtraLog.hpp -o ExtraLog.o


extern std::string GlobalLogFile;  // "./app.log"

struct logData {
    std::string type;  // DEBUG, INFO, WARNING, ERROR
    std::string functionName;
    std::string description;
};


bool writeLogFile(const logData data, const std::string filePath = GlobalLogFile) {
    std::ofstream logFile(filePath, std::ios_base::app);

    if (!logFile.is_open()) {
        return false;
    }

    time_t currentTime = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()); 
    logFile << std::put_time(localtime(&currentTime), "%Y-%m-%d %H:%M:%S") << "  " << data.type << "  " << data.functionName <<": " << data.description << "\n";

    logFile.close();
    return true;
}
