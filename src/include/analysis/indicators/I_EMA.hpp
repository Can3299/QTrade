#pragma once
#include <vector>

#include "variable.h"


struct settings_EMA {
    int period = 9;
};

std::vector<double> findEMA(const std::vector<double>& data, settings_EMA settings) {
    // Input Check
    if (data.empty() || data.size() < settings.period) {
        return {};
    }

    std::vector<double> ema(data.size(), 0.0);


    double alpha = 2.0 / (settings.period + 1);

    // First EMA
    double sum = 0.0;
    for (size_t i = 0; i < settings.period; i++) {
        sum += data[i];
    }
    ema[settings.period - 1] = sum / settings.period;

    // Normal EMA
    for (size_t i = settings.period; i < data.size(); i++) {
        ema[i] = alpha * data[i] + (1 - alpha) * ema[i - 1];
    }


    return ema;
}