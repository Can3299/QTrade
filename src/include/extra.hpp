#pragma once
#include "ExtraLog.hpp"


extern ExtraLog ExtraHppLog;


#ifdef EXTRA_USE_TIME
    #include <string>
    #include <cstdint>


    int64_t timeToSec(const std::string time) {
        if (time.empty()) {
            ExtraHppLog.write({"WARNING", "EXTRA timeToSec", "Input \"time\" is empty"});
            return 0;
        }

        char unit = time.back();
        int64_t value;

        try {
            value = std::stod(time.substr(0, time.length() - 1));
        } catch (const std::exception& e) {
            ExtraHppLog.write({"WARNING", "EXTRA timeToSec", "Time Parsing failure"});
            return 0;  // Parsing failure
        }

        switch (unit) {
            case 's': return value;  // Secods
            case 'm': return value * 60;  // Minutes
            case 'h': return value * 60 * 60;  // Hour
            case 'D': return value * 24 * 60 * 60;  // Day
            case 'M': return value * 30 * 24 * 60 * 60;  // Month
            case 'Y': return value * 365 * 24 * 60 * 60;  // Year
            default:  return 0;
        }
    }

    std::string secToTime(const int64_t sec) {
        if (sec <= 0) {
            ExtraHppLog.write({"WARNING", "EXTRA secToTime", "Input \"sec\" is empty"});
            return std::to_string(sec) + "s";
        }

    }
#endif
