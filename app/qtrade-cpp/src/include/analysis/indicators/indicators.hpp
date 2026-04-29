#pragma once
#include <vector>

#include "analysis/indicators/I_AllTimeHL.hpp"
#include "analysis/indicators/I_DailyBias.hpp"
#include "analysis/indicators/I_EMA.hpp"
//#include "analysis/indicators/I_ICTMarketStructure.hpp"
#include "analysis/indicators/I_Killzones.hpp"
#include "analysis/indicators/I_MACD.hpp"
#include "analysis/indicators/I_SuperTrend.hpp"


struct indicatorInfo {
    const char* version;
    const char* name;
    const char* developer;
    const char* lastUpdateTime;
};

inline const std::vector<indicatorInfo> getIndicatorInfo() {
    std::vector<indicatorInfo> strategyInfos;

    strategyInfos.push_back({"I_AllTimeHL", "QTrade", "1.0.0", "2025-10-8"});
    strategyInfos.push_back({"I_DailyBias", "QTrade"," 1.0.0", "2025-10-8"});
    strategyInfos.push_back({"I_EMA", "QTrade", "1.0.0", "2025-10-8"});
    //strategyInfos.push_back({"I_ICTMarketStructure", "QTrade", "1.0.0", "2025-10-8"});
    strategyInfos.push_back({"I_Killzones", "QTrade", "1.0.0", "2025-10-8"});
    strategyInfos.push_back({"I_MACD", "QTrade", "1.0.0", "2025-10-8"});
    strategyInfos.push_back({"I_SuperTrend", "QTrade", "1.0.0", "2025-10-8"});


    return strategyInfos;
}