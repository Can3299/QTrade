#pragma once
#include <ctime>
#include <fstream>
#include <chrono>
#include <iomanip>
#include <stdexcept>
#include <string>

// g++ -c ExtraLog.hpp -o ExtraLog.o


class ExtraLog {
private:

protected:
    std::string defaultLogFile;  // "./app.log"
    std::ofstream logFile;

public:
    struct LogData {
        std::string type;  // DEBUG, INFO, WARNING, ERROR
        std::string functionName;
        std::string description;
    };


    ExtraLog(const std::string& defaultLogFilePath) : defaultLogFile(defaultLogFilePath), logFile(defaultLogFile, std::ios_base::app) {
        if (!logFile.is_open()) {
            throw std::invalid_argument("WARNING  ExtraLog: The Log file cannot be opened | File Path: " + defaultLogFile + ".");
        }

    }


    virtual bool write(const LogData& data, const std::string& filePath = "") {  // If filePath is empty wire the logFile
        const time_t currentTime = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());


        if (!filePath.empty() && filePath != defaultLogFile) {
            std::ofstream customLogFile(filePath, std::ios_base::app);

            if (!customLogFile.is_open()) {
                return false;
            }


            logFile << std::put_time(localtime(&currentTime), "%Y-%m-%d %H:%M:%S") << "  " << data.type << "  " << data.functionName <<": " << data.description << "\n";

        } else {
            if (!logFile.is_open()) {
                return false;
            }


            logFile << std::put_time(localtime(&currentTime), "%Y-%m-%d %H:%M:%S") << "  " << data.type << "  " << data.functionName <<": " << data.description << "\n";
        }


        return true;
    }


    virtual ~ExtraLog() {
        logFile.close();
    }
};
