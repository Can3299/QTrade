#pragma once
#include <string>
#include <vector>
#include <chrono>

#include "variable.h"


struct varKillzones {
    std::string name;
    double high = 0;  // Lowest Double data;
    double low = 0;  // Highest Double data
};

struct killzone {
    std::string name;
    std::string startTime;  // "HH:MM"
    std::string endTime;  // "HH:MM"
};

struct settings_Killzones {
    enum candeTimes {OpenTime, CloseTime};

    std::string timezone = "UTC-4";
    candeTimes useCandleTime = CloseTime;

    // Killzones
    std::vector<killzone> killzones = {
        {"Asia", "20:00", "00:00"},
        {"London", "02:00", "05:00"},
        {"NewYorkAM", "09:30", "11:00"},
        {"NewYorkLunch", "12:00", "13:00"},
        {"NewYorkPM", "13:30", "16:00"}
    };
};

std::vector<varKillzones> findKillzones(const std::vector<Candle>& chartData, const settings_Killzones settings) {
    // Input Check
    if (chartData.empty()) {
        return {};
    }

    std::vector<varKillzones> killzonesData;
    killzonesData.reserve(chartData.size());
    int UTCOffset = 0;

    // Find UTC Offset
    if (settings.timezone.find("UTC") != std::string::npos) {
        UTCOffset = std::stoi(settings.timezone.substr(3));
    }


    for (const auto& c : chartData) {
        varKillzones kz;
        auto adjustedTime = std::chrono::seconds(((settings.useCandleTime == settings_Killzones::OpenTime) ? c.open_time : c.close_time) / 1000) + std::chrono::hours(UTCOffset);
        auto dayTime = std::chrono::floor<std::chrono::minutes>(adjustedTime % std::chrono::hours(24));
        int candleTime = static_cast<int>(dayTime.count());


        for (const auto& x : settings.killzones) {
            int startTime = (std::stoi(x.startTime.substr(0, 2)) * 60) + std::stoi(x.startTime.substr(3, 2));
            int endTime = (std::stoi(x.endTime.substr(0, 2)) * 60) + std::stoi(x.endTime.substr(3, 2));

            if (startTime <= candleTime && candleTime <= endTime) {
                kz.name = x.name;
                kz.high = c.high;
                kz.low = c.low;

                break;
            }
        }


        killzonesData.push_back(kz);
    }


    return killzonesData;
}

std::vector<varKillzones> findKillzonesHighLow(const std::vector<varKillzones>& killzoneData, const settings_Killzones settings) {
    std::vector<varKillzones> results;
    results.reserve(settings.killzones.size());

    // Start "results"
    for (const auto& c : settings.killzones) {
        varKillzones kz;

        kz.name = c.name;
        kz.high = -1e9;  // Lowest Double data;
        kz.low = 1e9;  // Highest Double data

    
        results.push_back(kz);
    }


    for (const auto& c : killzoneData) {
        for (auto& kz: results) {
            if (c.name == kz.name) {
                if (c.high > kz.high) {
                    kz.high = c.high;
                }

                if (c.low < kz.low) {
                    kz.low = c.low;
                }


                break;
            }
        }
    }


    return results;
}