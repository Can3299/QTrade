#pragma once
#include <string>
#include <cstdint>
#include <variant>
#include <map>


struct Candle {
    size_t index = 0;
    std::map<std::string, std::variant<bool>> feature;  // SwingHigh, SwingLow, BullishFVG, BearishFVG, ITH, ITL, LTH, LTL
    int64_t open_time;
    double open;
    double high;
    double low;
    double close;
    int64_t close_time;
    std::string candleSide;  // up/down/fail

    double medianPrice = (high + low) / 2;
    double ATR = 0;  // Average True Range
    double TR = 0;  // True Range
};
