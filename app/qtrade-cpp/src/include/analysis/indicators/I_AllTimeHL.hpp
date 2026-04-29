#pragma once
#include <vector>

#include "variable.h"


struct varAllTimeHL {
    double ATH = -1e9;  // Lowest Double data
    Candle ATHCandle;  // "All Time High" Candle data

    double ATL = 1e9;  // Highest Double data
    Candle ATLCandle;  // "All Time Low" Candle data
};

varAllTimeHL findAllTimeLevels(const std::vector<Candle>& chartData) {
    varAllTimeHL allTimeDatas;


    for (const auto& c : chartData) {
        if (c.high > allTimeDatas.ATH) {
            allTimeDatas.ATH = c.high;
            allTimeDatas.ATHCandle = c;
        }

        if (c.low < allTimeDatas.ATL) {
            allTimeDatas.ATL = c.low;
            allTimeDatas.ATLCandle = c;
        }
    }


    return allTimeDatas;
}