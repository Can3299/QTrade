#pragma once
#include <iostream>
#include <vector>

#include "variable.h"


size_t findEntry(vector<Candle>& chartData, vector<position>& positions, float& riskPercentage, float& riskReward, const size_t& lookBack, const size_t& tolerance, float& balance ,entryProtection& entryProtectionRules) {  // Entered or Not Entered
    size_t returnNumber = 0;

    for (int i = chartData.size() - 1; i >= 0; i--) {
        int entryCandleIndex = 0;

        // Intermediate Term High(ITH)/Intermediate Term Low(ITL)
        if (chartData[i].feature.find("ITH") != string::npos || chartData[i].feature.find("ITL") != string::npos || chartData[i].feature.find("LTH") != string::npos || chartData[i].feature.find("LTL") != string::npos) {  // If Any ICT Market Structure
            for (int x = i; x <= chartData.size() - 1; x++) {
                // Find Entry Swing
                if (chartData[x].feature.find("SwingHigh") != string::npos || chartData[i].feature.find("SwingLow") != string::npos) {
                    entryCandleIndex = chartData[x].index;
                    break;
                }
            }
        }

        if (chartData[i].feature.find("ITH") != string::npos) {
            if (entryProtectionRules.entryProtections && entryProtectionRules.counterTrend && !entryProtectionRules.counterTrendEntry.empty()) {
                if (entryProtectionRules.counterTrendEntry == "down") {
                    addPosition(chartData, positions, riskPercentage, riskReward, "Short", "ITH", balance, entryProtectionRules, entryCandleIndex);
                }
            } else {
                addPosition(chartData, positions, riskPercentage, riskReward, "Short", "ITH", balance, entryProtectionRules, entryCandleIndex);
            }

            returnNumber ++;
        } else if (chartData[i].feature.find("ITL") != string::npos) {
            if (entryProtectionRules.entryProtections && entryProtectionRules.counterTrend && !entryProtectionRules.counterTrendEntry.empty()) {
                if (entryProtectionRules.counterTrendEntry == "up") {
                    addPosition(chartData, positions, riskPercentage, riskReward, "Long", "ITL", balance, entryProtectionRules, entryCandleIndex);
                }
            } else {
                addPosition(chartData, positions, riskPercentage, riskReward, "Long", "ITL", balance, entryProtectionRules, entryCandleIndex);
            }

            returnNumber ++;
        }

        // Long Term High(LTH)/Long Term Low(LTL)
        if (chartData[i].feature.find("LTH") != string::npos) {
            if (entryProtectionRules.entryProtections && entryProtectionRules.counterTrend  && !entryProtectionRules.counterTrendEntry.empty()) {
                if (entryProtectionRules.counterTrendEntry == "down") {
                    addPosition(chartData, positions, riskPercentage, riskReward, "Short", "LTH", balance, entryProtectionRules, entryCandleIndex);
                }
            } else {
                addPosition(chartData, positions, riskPercentage, riskReward, "Short", "LTH", balance, entryProtectionRules, entryCandleIndex);
            }

            returnNumber ++;
        } else if (chartData[i].feature.find("LTL") != string::npos) {
            if (entryProtectionRules.entryProtections && entryProtectionRules.counterTrend && !entryProtectionRules.counterTrendEntry.empty()) {
                if (entryProtectionRules.counterTrendEntry == "up") {
                    addPosition(chartData, positions, riskPercentage, riskReward, "Long", "LTL", balance, entryProtectionRules, entryCandleIndex);
                }
            } else {
                addPosition(chartData, positions, riskPercentage, riskReward, "Long", "LTL", balance, entryProtectionRules, entryCandleIndex);
            }

            returnNumber ++;
        }
    }
    return returnNumber;
}

string backtest(const string& symbol, const string& timeframe, const int& candleDataLength, const size_t& lookBack, float& balance, float& beforeBalance, float& riskPercentage, float& riskReward, const size_t& tolerance, entryProtection& entryProtectionRules) {  // Successful or Unsuccessful
    vector<Candle> chartData;
    vector<Candle> backtestData;
    vector<position> positions;
    string finalStatus;

    string backtestAddr = "https://api.binance.com/api/v3/klines?symbol=" + symbol + "&interval=" + timeframe + "&limit=" + to_string(candleDataLength);

    if (!getData(chartData, backtestAddr)) {
        writeLogFile("backtest Error: Network Error.", "./data/tradingBot.log");
        cout << "Network Error" << endl;
        return;
    }

    // Backtest
    for (const auto& c : chartData) {
        backtestData.push_back(c);

        analyzeChart(backtestData, lookBack, entryProtectionRules);

        findEntry(backtestData, positions, riskPercentage, riskReward, lookBack, tolerance, balance, entryProtectionRules);

        checkEntrys(backtestData, positions);

        for (auto& x : backtestData) {
            x.feature.clear();
        }

        cout << c.index << "   " << "Feature: " << c.feature << "   " << "Open: " << c.open << "   " << "High: " << c.high << "   " << "Low: " << c.low << "   " << "Close: " << c.close << endl;
    }

    // Find before and after balance
    {
        for (const auto& c : positions) {
            if (c.result == "TP") {
                balance += (balance * riskReward) / 100;
            } else if (c.result == "SL") {
                balance -= (balance * riskPercentage) / 100;
            }
        }
    }

    int backtestCount = chartData.size();

    int networkErrorCount = 0;
    return returnStatus(positions, symbol, balance, beforeBalance, riskPercentage, riskReward, backtestCount, networkErrorCount, true);
}

void testStrategyParam(const vector<Candle> chartData, const string symbol, const string timeframe, const int candleDataLength, float startBalance, float& riskPercentage, float& riskReward, const size_t& lookBack, const size_t& tolerance, entryProtection& entryProtectionRules) {
    vector<Candle> backtestData;
    vector<position> positions;
    int positionsSize = 0;
    float totalRR;

    float beforeBalance = startBalance;

    for (const auto& c : chartData) {
        backtestData.push_back(c);

        analyzeChart(backtestData, lookBack, entryProtectionRules);

        findEntry(backtestData, positions, riskPercentage, riskReward, lookBack, tolerance, startBalance, entryProtectionRules);

        checkEntrys(backtestData, positions);
    }

    if (!positions.empty()) {
        if (positionsSize != positions.size()) {
            // Find last Positions
            for (size_t i = positionsSize; positionsSize < positions.size(); i++) {
                cout << positions[i].index << ")" << "   "
                << "Result: " << positions[i].result << "   " 
                << "Type  : " << positions[i].type << "   " 
                << "EntryP: " << positions[i].entryPrice << "   " 
                << "SLPric: " << positions[i].SLPrice << "   " 
                << "TPPric: " << positions[i].TPPrice << "   " 
                << "SLRisk: " << positions[i].SLRisk << "   "
                << "Quanti: " << positions[i].quantity << "   "
                << "Signal: " << positions[i].signalType << endl;
            }

            positionsSize = positions.size();
        }
    }

    // Find total RR
    {
        for (const auto& c : positions) {
            if (c.result == "TP") {
                totalRR += riskReward * riskPercentage;
            } else if (c.result == "SL") {
                totalRR -= riskPercentage;
            }
        }
    }

    int networkError = 0;
    cout << returnStatus(positions, symbol, startBalance, beforeBalance, riskPercentage, riskReward, positionsSize, networkError, false);
}