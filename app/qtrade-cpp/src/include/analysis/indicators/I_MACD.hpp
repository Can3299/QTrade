#pragma once
#include <vector>

#include "I_EMA.hpp"


struct VarMACD {
    //double zeroLine = 0;
    double macdLine;
    double signalLine;
    double histogram;
};

struct Settings_MACD {
    int fastLength = 12;
    int slowLength = 26;
    int signalSmooth = 9;
};


std::vector<VarMACD> analyzeWithMACD(const std::vector<double>& data, const Settings_MACD settings) {
    // Input Check
    if (data.empty()) {
        return {};
    }


    // Caculate EMA
    std::vector<double> macd(data.size(), 0.0);  // MACD Line
    std::vector<double> signal;  // Signal Line
    std::vector<double> histogram(data.size(), 0.0);  // Histogram

    std::vector<double> emaFast = findEMA(data, {settings.fastLength});  // Fast Length
    std::vector<double> emaSlow = findEMA(data, {settings.slowLength});  // Slow Length

    if (emaFast.empty() || emaSlow.empty()) {
        return {};
    }


    // MACD Line
    for (size_t i = 0; i < data.size(); i++) {
        macd[i] = emaFast[i] - emaSlow[i];
    }

    // Sinyal Line
    signal = findEMA(macd, {settings.signalSmooth});
    if (signal.empty()) {
        return {};
    }

    // Histogram
    for (size_t i = 0; i < data.size(); i++) {
        histogram[i] = macd[i] - signal[i];
    }


    std::vector<VarMACD> returnData;
    for (size_t i = 0; i < data.size(); i++) {
        VarMACD data = {
            macd[i],
            signal[i],
            histogram[i]
        };

        returnData.push_back(data);
    }
    return returnData;
}
