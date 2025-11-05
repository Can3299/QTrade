#pragma once
#include <string>
#include <vector>

#include "variable.h"
#include "order/order.hpp"
#include "analysis/indicators/I_Killzones.hpp"
#ifdef STRATEGY_USE_TESTING
    #include <iostream>
    #include <thread>
    #include <algorithm>

    #define EXTRA_USE_TIME

    #include "network.hpp"
    #include "ASCIIColors.hpp"
#endif


namespace sNewYorkLunch {
    inline constexpr const char* name = "S_NYLunch";
    inline constexpr const char* developer = "QTrade";
    inline constexpr const char* version = "1.0.0";
    inline constexpr const char* lastUpdateTime = "2025-10-08";

    struct EntryProtection {
        enum TPPoint {LunchHighLow, RRBased};

        settings_Killzones I_KillzoneSettings;
        std::string lunchKillzoneName = "NewYorkLunch";
        TPPoint tpType = LunchHighLow;

        bool useProtectionRules = true;
        bool lookCandleCloses = true;
    };


    bool findEntry(std::vector<Candle>& chartData, std::vector<varKillzones>& killzoneHighLow, std::vector<order::Entry>& positions, order::Entry defaultOrderSettings, EntryProtection entryProtectionRules, order::EntryProtection entryProtectionRules_order) {
        // Input Check
        if (chartData.empty() || killzoneHighLow.empty()) {
            return false;
        }


        varKillzones lunchKillzone;
        size_t lunchCandleIndex = 0;


        for (size_t i = static_cast<int>(killzoneHighLow.size() - 1); i >= 0; i--) {
            if (killzoneHighLow[i].name == entryProtectionRules.lunchKillzoneName) {
                lunchCandleIndex = i;
                lunchKillzone = killzoneHighLow.at(i);
                break;

            }
        }

        if (lunchCandleIndex == 0) {
            return false;
        }

        int entryCandleIndex = -1;
        order::Entry::Direction entrySide;
        for (size_t i = lunchCandleIndex; i < chartData.size(); i++) {
            if (chartData[i].high > lunchKillzone.high) {
                entryCandleIndex = i;
                entrySide = order::Entry::Direction::Short;
                break;

            } else if (chartData[i].low < lunchKillzone.low) {
                entryCandleIndex = i;
                entrySide = order::Entry::Direction::Long;
                break;

            }
        }

        if (entryCandleIndex == -1) {
            return false;
        }


        // Entry Protection Rules
        if (entryProtectionRules.useProtectionRules) {
            if (entryProtectionRules.lookCandleCloses) {
                if (entrySide == order::Entry::Direction::Long) {
                    if (chartData.at(entryCandleIndex).close >= lunchKillzone.high) {
                        return false;
                    }
                } else if (entrySide == order::Entry::Direction::Short) {
                    if (chartData.at(entryCandleIndex).close <= lunchKillzone.low) {
                        return false;
                    }
                }
            }
        }


        double tpPrice = defaultOrderSettings.TPPrice;
        if (entryProtectionRules.tpType == entryProtection::LunchHighLow && tpPrice == 0.0) {
            if (entrySide == order::Entry::Direction::Long) {
                tpPrice = lunchKillzone.high;

            } else if (entrySide == order::Entry::Direction::Short) {
                tpPrice = lunchKillzone.low;

            }
        }

        order::Entry newEntry;
        //newEntry.index = 0;
        newEntry.type = entrySide;
        newEntry.status = order::Entry::Result::Open;
        newEntry.signalReason = "S_NYLunch";
        newEntry.enteredCandle = chartData.back();
        newEntry.analizedCandle = chartData[entryCandleIndex];
        newEntry.quantity = defaultOrderSettings.quantity;
        newEntry.entryPrice = chartData.back().open;
        newEntry.TPPrice = tpPrice;
        newEntry.SLPrice = ((defaultOrderSettings.SLPrice == 0.0) ? ((entrySide == order::Entry::Direction::Long) ? chartData.at(entryCandleIndex).high : chartData.at(entryCandleIndex).low) : defaultOrderSettings.SLPrice);
        newEntry.riskReward = defaultOrderSettings.riskReward;
        newEntry.riskPercentage = defaultOrderSettings.riskPercentage;
        newEntry.entryIsOpen = false;

        if (order::addPosition(chartData, positions, newEntry, entryProtectionRules_order)) {
            log.write({"INFO", "NYLunch findEntry", "New Entry opened"});
            return true;
        }
        return false;
    }

    #ifdef STRATEGY_USE_TESTING
        bool featuretest(const std::string& exchange, const std::string& timeframe, order::entry defaultOrderSettings, entryProtection& entryProtectionRules, order::entryProtection entryProtectionRules_order, settings_Killzones settings_killzones, std::string getDataMethot = "websocket", const std::string controlTime = "30s") {  // getDataMethot = get/websocket/getUnlimited <time>
            std::vector<Candle> chartData;
            std::vector<order::entry> positions;
            std::string baseCurrency = exchange.substr(0, exchange.find("/"));  // Return character before "/" in "exchange"
            std::string quoteCurrency = exchange.substr(exchange.find("/") + 1);  // Return character after "/" in "exchange"
            const std::string apiAddr = "https://api.binance.com/api/v3/klines?symbol=" + baseCurrency + quoteCurrency + "&interval=" + timeframe + "&limit=" + "900";
            int checkCount = 0;
            int networkErrorCount = 0;


            if (getDataMethot == "websocket") {
                std::string exchangeLower = baseCurrency + quoteCurrency;
                std::transform(exchangeLower.begin(), exchangeLower.end(), exchangeLower.begin(), ::tolower);

                std::thread tWebsocket(conncetWebsocket, std::ref(chartData), "stream.binance.com", "9443", "/ws/" + exchangeLower + "@kline_" + timeframe, std::ref(apiAddr), std::ref(networkErrorCount), true);
                tWebsocket.detach();
            }

            while(true) {
                // Get Chart Data
                chartData.clear();
                if (getDataMethot == "get") {
                    chartData = getChartData(apiAddr);

                } else if (getDataMethot.find("getUnlimited ") != std::string::npos) {
                    chartData = getUnlimitedChartData(exchange, timeframe,  getDataMethot.substr(getDataMethot.find("getUnlimited") + 1));

                } else {
                    return false;

                }

                if (chartData.empty()) {
                    networkErrorCount++;


                    std::this_thread::sleep_for(std::chrono::seconds(timeToSec(controlTime)));
                    continue;
                }
                chartData.pop_back();  // Remove the last Candle because the last Candle is open

                clearScreen();


                // Analyze Chart
                {
                    std::vector<varKillzones> killzoneData = findKillzones(chartData, settings_killzones);
                    std::vector<varKillzones> killzoneHighLow = findKillzonesHighLow(killzoneData, settings_killzones);
                    findEntry(chartData, killzoneHighLow, positions, defaultOrderSettings, entryProtectionRules, entryProtectionRules_order);

                    order::checkEntrys(chartData, positions);
                }


                for (auto& c : chartData) {
                    std::cout << c.index << "   " << "Feature: ";
                    for (const auto& kv : c.feature) {
                        std::cout << "Value: " << kv.first << ", Result: ";
                        visit([](auto&& arg) {std::cout << arg;}, kv.second);
                        std::cout << "   ";
                    }
                    std::cout << "Open: " << c.open << "   " << "High: " << c.high << "   " << "Low: " << c.low << "   " << "Close: " << c.close << std::endl;

                    c.feature.clear();
                }


                checkCount++;
                std::cout << order::returnStatus(positions, exchange, timeframe, entryProtectionRules_order.balance, checkCount, networkErrorCount, 0, true);
                std::this_thread::sleep_for(std::chrono::seconds(timeToSec(controlTime)));
            }
        }

        std::string backtest(const std::string& exchange, const std::string& timeframe, const std::string& time, order::entry defaultOrderSettings, entryProtection& entryProtectionRules, order::entryProtection entryProtectionRules_order, settings_Killzones settings_killzones) {
            std::vector<Candle> chartData;
            std::vector<Candle> backtestData;
            std::vector<order::entry> positions;
            int backtestCount = 0;
            int networkErrorCount = 0;


            chartData = getUnlimitedChartData(exchange, timeframe, time);
            if (chartData.empty()) {
                networkErrorCount++;
                log.write({"ERROR", "MACD Backtest", "Network Error"});
            }
            chartData.pop_back();  // Remove the last Candle because the last Candle is open


            for (const auto& c : chartData) {
                // Load Chart Data to Backtest Data
                backtestData.push_back(c);


                // Analyze Chart
                {                
                    std::vector<varKillzones> killzoneData = findKillzones(backtestData, settings_killzones);
                    std::vector<varKillzones> killzoneHighLow = findKillzonesHighLow(killzoneData, settings_killzones);
                    findEntry(backtestData, killzoneHighLow, positions, defaultOrderSettings, entryProtectionRules, entryProtectionRules_order);

                    order::checkEntrys(backtestData, positions);
                }


                std::cout << c.index << "   " << "Feature: " << "Open: " << c.open << "   " << "High: " << c.high << "   " << "Low: " << c.low << "   " << "Close: " << c.close << std::endl;

                /*
                cout << c.index << "   " << "Feature: ";
                for (const auto& [key, value] : backtestData.back().feature) {
                    cout << "Key: " << key << ", Value: ";
                    visit([](auto&& arg) {
                        cout << arg;
                    }, value);
                    cout << "   ";
                }
                cout << "Open: " << c.open << "   " << "High: " << c.high << "   " << "Low: " << c.low << "   " << "Close: " << c.close << endl;
                */

                for (auto& x : backtestData) {
                    x.feature.clear();
                }
            }


            backtestCount = backtestData.size();
            return order::returnStatus(positions, exchange, timeframe, entryProtectionRules_order.balance, backtestCount, networkErrorCount, 0, true);
        }
    #endif
}