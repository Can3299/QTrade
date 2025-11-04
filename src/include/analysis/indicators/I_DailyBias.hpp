#pragma once
#include <string>
#include <vector>

#include "variable.h"
#include "analysis/indicators/I_AllTimeHL.hpp"


struct varDailyBias {
    enum Direction {Up, Consalidation, Down, Unknown};

    Direction bias = Unknown;  // "up"/"consolidation"/'"down"/"unknown"
};

struct settings_DailyBias {
    double biasTolerance = 0.0;  // Price
    bool useATXProtection = false;  // It is not recommended to use Daily Bias when the price reaches ATH or ATL, if setting set to true,  ATX functio return nothing in ATX situations
    bool useSweepAsReversal = false;  // If the bias is "down", the sweep of the previous day 's low indicates that the Bias is now "up"
};

std::vector<varDailyBias> findDailyBias(std::vector<Candle> chartData, settings_DailyBias settings) {
    // Input Check
    if (chartData.empty()) {
        return {};
    }

    std::vector<varDailyBias> biasData;
    biasData.reserve(chartData.size());


    // ATX Protection
    if (settings.useATXProtection) {
        if (findAllTimeLevels(chartData).ATHCandle.index == chartData.back().index) {
            return {};
        }
    }

    for (size_t i = 1; i < chartData.size(); i++) {
        varDailyBias bias;
        const auto& yesterdayCandle = chartData[i - 1];
        const auto& todayCandle = chartData[i];


        if (todayCandle.close > yesterdayCandle.high + settings.biasTolerance) {
            bias.bias = varDailyBias::Direction::Up;

        } else if (todayCandle.close < yesterdayCandle.low - settings.biasTolerance) {
            bias.bias = varDailyBias::Direction::Down;

        } else if (todayCandle.close < yesterdayCandle.high + settings.biasTolerance || todayCandle.close < yesterdayCandle.low - settings.biasTolerance) {
            bias.bias = varDailyBias::Direction::Consalidation;

        } else {

            bias.bias = varDailyBias::Direction::Unknown;
        }

        // Sweep As A Reversal
        if (settings.useSweepAsReversal) {
            if (bias.bias != varDailyBias::Direction::Up && bias.bias != varDailyBias::Direction::Down) {
                if (todayCandle.high > yesterdayCandle.high + settings.biasTolerance && todayCandle.low < yesterdayCandle.low + settings.biasTolerance) {
                    bias.bias = varDailyBias::Direction::Consalidation;

                } else if (todayCandle.high > yesterdayCandle.high + settings.biasTolerance) {
                    bias.bias = varDailyBias::Direction::Down;

                } else if (todayCandle.low < yesterdayCandle.low + settings.biasTolerance) {
                    bias.bias = varDailyBias::Direction::Up;

                } else {

                    bias.bias = varDailyBias::Direction::Consalidation;
                }
            }
        }


        biasData.push_back(bias);
    }


    return biasData;
}
