#pragma once
#include <vector>

#include "variable.h"
#include "ExtraLog.hpp"


void analyzeChart(std::vector<Candle>& chartData, std::vector<bool> analyzeType = {true, true, true, true}) {
    // Input Check
    if (chartData.empty()) {
        return;
    }
    if (analyzeType.size() != 4) {
        return;
    }


    // Find Candle Side
    if (analyzeType[0]) {
        for (auto& c : chartData) {
            if (c.close > c.open) {
                c.candleSide = "up";
            } else if (c.open > c.close) {
                c.candleSide = "down";
            } else {
                c.candleSide = "fail";
            }
        }
    }

    // Find ICT Swing High/Low
    if (analyzeType[1]) {
        for (size_t i = 1; i < chartData.size() - 1; i++) {
            const Candle& prev = chartData[i - 1];
            const Candle& curr = chartData[i];
            const Candle& next = chartData[i + 1];

            // Swing High
            if (prev.high < curr.high && curr.high > next.high) {
                chartData[i].feature["SwingHigh"] = true;
            }

            // Swing Low
            if (prev.low > curr.low && curr.low < next.low) {
                chartData[i].feature["SwingLow"] = true;
            }
        }
    }

    // Find ICT Gaps(FVG/IFVG/Volume Imbalance)
    if (analyzeType[2]) {
        for (size_t i = 1; i < chartData.size() - 1; i++) {
            const Candle& prev = chartData[i - 1];
            const Candle& curr = chartData[i];
            const Candle& next = chartData[i + 1];

            // Bullish Fair Value Gap(FVG)
            if (prev.high < next.low) {
                chartData[i].feature["BullishFVG"] = true;
            }

            // Bearish Fair Value Gap(FVG)
            if (prev.low > next.high) {
                chartData[i].feature["BearishFVG"] = true;
            }


            // Volume Imbalance
            if (curr.candleSide == "up") {
                if (prev.high < curr.low) {
                    chartData[i].feature["ValumeImbalance"] = true;
                }

                if (curr.high < next.low) {
                    chartData[i].feature["ValumeImbalance"] = true;
                }
            } else if (curr.candleSide == "down") {
                if (curr.high > prev.low) {
                    chartData[i].feature["ValumeImbalance"] = true;
                }

                if (curr.low > next.high) {
                    chartData[i].feature["ValumeImbalance"] = true;
                }
            }
        }
    }

    // Find Candle ATR
    if (analyzeType[3]) {
        size_t ATRLength = 10;

        for (size_t i = 1; i < chartData.size(); i++) {
            chartData[i].TR = std::max(chartData[i].high - chartData[i].low, std::max(std::abs(chartData[i].high - chartData[i - 1].close), std::abs(chartData[i].low - chartData[i - 1].close)));
            
            if (i == ATRLength) {
                double sumTR = 0.0;  // Summary True Range

                for (size_t j = 1; j <= ATRLength; j++) {
                    sumTR += chartData[i - j + 1].TR;
                }
                chartData[i].ATR = sumTR / ATRLength;
            } else {
                chartData[i].ATR = (chartData[i - 1].ATR * (ATRLength - 1) + chartData[i].TR) / ATRLength;  // Wilder’s smoothing
            }
        }
    }
}