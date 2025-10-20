#pragma once


#ifdef USE_TIME
    #include <string>
    #include <cstdint>

    #include "ExtraLog.hpp"


    int64_t timeToSec(const std::string time) {
        if (time.empty()) {
            writeLogFile({"WARNING", "EXTRA timeToSec", "Input Time is empty"});
            return 0;
        }

        char unit = time.back();
        int64_t value;

        try {
            value = std::stod(time.substr(0, time.length() - 1));
        } catch (const std::exception& e) {
            writeLogFile({"WARNING", "EXTRA timeToSec", "Time Parsing failure"});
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
#endif
