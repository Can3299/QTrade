#pragma once
#include <vector>

#include "variable.h"


struct VarSuperTrend {
    enum TrendType {Up, Down};

    TrendType trend;
    double upperBand;
    double lowerBand;
};

struct Settings_SuperTrend {
    double factor = 3.0;
};


std::vector<VarSuperTrend> findSuperTrend(const std::vector<Candle>& chartData, const Settings_SuperTrend settings) {
    // Input Check
    if (chartData.empty()) {
        return {};
    }


    // Find SuperTrend
    std::vector<VarSuperTrend> superTrendData;
    superTrendData.reserve(chartData.size());

    for (size_t i = 0; i < chartData.size(); ++i) {
        VarSuperTrend st;

        double medianPrice = chartData[i].medianPrice;
        double atr = chartData[i].ATR;

        double upperBandCalc = medianPrice + atr * settings.factor;
        double lowerBandCalc = medianPrice - atr * settings.factor;

        if (i == 0) {
            // Set first variable
            st.upperBand = upperBandCalc;
            st.lowerBand = lowerBandCalc;
            st.trend = (chartData[i].close > lowerBandCalc) ? VarSuperTrend::Up : VarSuperTrend::Down;
        } else {
            // After Datas
            const VarSuperTrend& prev = superTrendData[i - 1];

            if (prev.trend == VarSuperTrend::Up) {
                // Lower band
                lowerBandCalc = std::max(lowerBandCalc, prev.lowerBand);
                st.lowerBand = lowerBandCalc;
                st.upperBand = upperBandCalc;

                if (chartData[i].close < lowerBandCalc) {
                    // Trend changed
                    st.trend = VarSuperTrend::Down;
                    st.upperBand = upperBandCalc;
                } else {
                    st.trend = VarSuperTrend::Up;
                }
            } else if (prev.trend == VarSuperTrend::Down) {
                // Upper band
                upperBandCalc = std::min(upperBandCalc, prev.upperBand);
                st.upperBand = upperBandCalc;
                st.lowerBand = lowerBandCalc;

                if (chartData[i].close > upperBandCalc) {
                    // Trend changed
                    st.trend = VarSuperTrend::Up;
                    st.lowerBand = lowerBandCalc;
                } else {
                    st.trend = VarSuperTrend::Down;
                }
            }
        }

        superTrendData.push_back(st);
    }


    return superTrendData;
}