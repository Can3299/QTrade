#pragma once
#include "ExtraLog.hpp"


extern ExtraLog ExtraHppLog;


#ifdef EXTRA_USE_TIME
    #include <string>
    #include <vector>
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
        if (sec == 0) {
            ExtraHppLog.write({"INFO", "EXTRA secToTime", "Input seconds is zero"});
            return "0s";
        }

        bool negative = sec < 0;
        uint64_t s = negative ? -sec : sec;

        struct Unit { char symbol; uint64_t secs; };
        const Unit units[] = {
            {'Y', 365ULL * 24ULL * 60ULL * 60ULL},
            {'M', 30ULL  * 24ULL * 60ULL * 60ULL},
            {'D', 24ULL  * 60ULL * 60ULL},
            {'h', 60ULL  * 60ULL},
            {'m', 60ULL},
            {'s', 1ULL}
        };


        std::vector<std::string> parts;
        for (const auto& u : units) {
            if (s >= u.secs) {
                uint64_t count = s / u.secs;
                s %= u.secs;

                parts.push_back(std::to_string(count) + u.symbol);
            }
        }


        if (parts.empty())  {
            return "0s";
        }


        std::string result;
        if (negative) {
            result.push_back('-');
        }

        for (size_t i = 0; i < parts.size(); ++i) {
            result += parts[i];
            if (i + 1 < parts.size()) result += " ";
        }

        return result;
    }
#endif
