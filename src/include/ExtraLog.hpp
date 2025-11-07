#pragma once
#include <string>
#include <fstream>
#include <iomanip>
#include <chrono>
#include <ctime>
#include <stdexcept>


#ifdef EXTRALOG_INCLUDE_EXTRA
    #include <iostream>
    #include "extra.hpp"  // Need for settings::writeFile = <time>
#endif

// g++ -c ExtraLog.hpp -o ExtraLog.o


class ExtraLog {
public:
    struct Settings {
        std::string writeFile = "immediately";  // immediately: When the function is called | bufferFull: When the function fills the file buffer | <time>: Custom Time(10s/1h) | 


        Settings() = default;
        Settings(const Settings& settingsCall) : writeFile(settingsCall.writeFile) {}
    };

    struct LogData {
        std::string type;  // DEBUG, INFO, WARNING, ERROR
        std::string functionName;
        std::string description;
    };

private:

protected:
    std::string defaultLogFile;  // "./app.log"
    Settings defaultSettings;
    std::ofstream logFile;

public:
    ExtraLog(const std::string& defaultLogFilePath, const Settings& defaultSettingsData) : defaultLogFile(defaultLogFilePath), logFile(defaultLogFile, std::ios_base::app), defaultSettings(defaultSettingsData) {
        if (!logFile.is_open()) {
            throw std::invalid_argument("WARNING  ExtraLog: The Log file cannot be opened | File Path: " + defaultLogFile + ".");
        }

        if (defaultSettings.writeFile != "immediately" && defaultSettings.writeFile == "bufferFull") {
            #ifdef EXTRALOG_INCLUDE_EXTRA
                if (timeToSec(defaultSettings.writeFile) == 0) {
                    throw std::invalid_argument("WARNING  ExtraLog: Settings.writeFile does not have a suitable value | Value: " + defaultSettings.writeFile + ".");
                }
            #endif
        }
    }


    virtual bool write(const LogData& data, const std::string& filePath = "", const Settings& settings = Settings()) {  // If filePath is empty wire the logFile
        const time_t currentTime = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());


        if (!filePath.empty() && filePath != defaultLogFile) {
            std::ofstream customLogFile(filePath, std::ios_base::app);

            if (!customLogFile.is_open()) {
                return false;
            }


            logFile << std::put_time(localtime(&currentTime), "%Y-%m-%d %H:%M:%S") << "  " << data.type << "  " << data.functionName <<": " << data.description << "\n";
            customLogFile.close();
        } else {
            if (!logFile.is_open()) {
                return false;
            }


            logFile << std::put_time(localtime(&currentTime), "%Y-%m-%d %H:%M:%S") << "  " << data.type << "  " << data.functionName <<": " << data.description << "\n";
        }


        // Write to a real file
        if (settings.writeFile.empty()) {  // Default
            Settings defaultValues;
            if (defaultValues.writeFile == "immediately") {
                logFile.flush();

            } else if (defaultValues.writeFile == "bufferFull") {
                // Do Nothing

            }
        }


        return true;
    }


    virtual ~ExtraLog() {
        logFile.close();
    }
};
