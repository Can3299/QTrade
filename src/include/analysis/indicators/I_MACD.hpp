#pragma once
#include <string>
#include <vector>

#include "ExtraLog.hpp"
#include "variable.h"
#include "I_EMA.hpp"


struct varMACD {
    //double zeroLine = 0;
    double macdLine;
    double signalLine;
    double histogram;
};

struct settings_MACD {
    int fastLength = 12;
    int slowLength = 26;
    int signalSmooth = 9;
};


std::vector<varMACD> analyzeWithMACD(std::vector<double>& data, settings_MACD settings) {
    // Input Check
    if (data.empty()) {
        return {};
    }

    // Caculate EMA
    std::vector<double> ema12 = findEMA(data, {settings.fastLength});
    std::vector<double> ema26 = findEMA(data, {settings.slowLength});

    if (ema12.empty() || ema26.empty()) {
        return {};
    }


    // MACD Line
    std::vector<double> macd(data.size(), 0.0);
    for (size_t i = 0; i < data.size(); i++) {
        macd[i] = ema12[i] - ema26[i];
    }

    // Sinyal Line
    std::vector<double> signal = findEMA(macd, {settings.signalSmooth});

    // Histogram
    std::vector<double> hist(data.size(), 0.0);
    for (size_t i = 0; i < data.size(); i++) {
        hist[i] = macd[i] - signal[i];
    }


    std::vector<varMACD> returnData;
    for (size_t i = 0; i < data.size(); i++) {
        varMACD data = {
            macd[i],
            signal[i],
            hist[i]
        };

        returnData.push_back(data);
    }
    return returnData;
}
