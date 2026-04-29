#pragma once
#include <vector>

#include "analysis/strategies/S_MACD/MACD.hpp"
#include "analysis/strategies/S_NYLunch/NYLunch.hpp"


struct strategyInfo {
    const char* name;
    const char* version;
    const char* developer;
    const char* lastUpdateTime;
};

inline const std::vector<strategyInfo> getStrategyInfo() {
    std::vector<strategyInfo> strategyInfos;

    strategyInfos.push_back({sMACD::name, sMACD::developer, sMACD::version, sMACD::lastUpdateTime});
    strategyInfos.push_back({sNewYorkLunch::name, sNewYorkLunch::version, sNewYorkLunch::developer, sNewYorkLunch::lastUpdateTime});


    return strategyInfos;
}