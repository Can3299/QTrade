#pragma once
#include <string>
#include <vector>

#include "variable.h"


struct varSuperTrend {
    enum trendType {Up, Down};

    trendType trend;  // "up"/"down"
    double upperBand;
    double lowerBand;
};

struct settings_SuperTrend {
    double factor = 3.0;
};


std::vector<varSuperTrend> findSuperTrend(std::vector<Candle>& chartData, settings_SuperTrend settings) {
    // Input Check
    if (chartData.empty()) {
        return {};
    }

    // Find SuperTrend
    std::vector<varSuperTrend> superTrendData;
    superTrendData.reserve(chartData.size());

    for (size_t i = 0; i < chartData.size(); ++i) {
        varSuperTrend st;

        double medianPrice = chartData[i].medianPrice;
        double atr = chartData[i].ATR;

        double upperBandCalc = medianPrice + atr * settings.factor;
        double lowerBandCalc = medianPrice - atr * settings.factor;

        if (i == 0) {
            // Set first variable
            st.upperBand = upperBandCalc;
            st.lowerBand = lowerBandCalc;
            st.trend = (chartData[i].close > lowerBandCalc) ? varSuperTrend::Up : varSuperTrend::Down;
        } else {
            // After Datas
            const varSuperTrend& prev = superTrendData[i - 1];

            if (prev.trend == varSuperTrend::Up) {
                // Lower band
                lowerBandCalc = std::max(lowerBandCalc, prev.lowerBand);
                st.lowerBand = lowerBandCalc;
                st.upperBand = upperBandCalc;

                if (chartData[i].close < lowerBandCalc) {
                    // Trend changed
                    st.trend = varSuperTrend::Down;
                    st.upperBand = upperBandCalc;
                } else {
                    st.trend = varSuperTrend::Up;
                }
            } else if (prev.trend == varSuperTrend::Down) {
                // Upper band
                upperBandCalc = std::min(upperBandCalc, prev.upperBand);
                st.upperBand = upperBandCalc;
                st.lowerBand = lowerBandCalc;

                if (chartData[i].close > upperBandCalc) {
                    // Trend changed
                    st.trend = varSuperTrend::Up;
                    st.lowerBand = lowerBandCalc;
                } else {
                    st.trend = varSuperTrend::Down;
                }
            }
        }

        superTrendData.push_back(st);
    }


    return superTrendData;
}