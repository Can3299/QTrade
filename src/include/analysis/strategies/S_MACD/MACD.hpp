#pragma once
#include <vector>

#include "variable.h"
#include "order/order.hpp"
#include "analysis/indicators/I_MACD.hpp"
#include "analysis/indicators/I_SuperTrend.hpp"
#ifdef STRATEGY_STRATEGY_USE_TESTING
    #include <iostream>
    #include <thread>
    #include <string>
    #include <algorithm>

    #include "network.hpp"
    #include "extra.hpp"
    #include "analysis/PriceAction.hpp"
    #include "ASCIIColors.hpp"
#endif


// Strategy MACD
namespace sMACD {
    inline constexpr const char* name = "S_MACD";
    inline constexpr const char* developer = "QTrade";
    inline constexpr const char* version = "1.0.0";
    inline constexpr const char* lastUpdateTime = "2025-10-08";

    struct entryProtection {
        enum CheckCandle {EntryCandle, CurrentCandle};

        bool useProtectionRules = true;
        CheckCandle checkCandle = CurrentCandle;
        bool trendProtection = true;  // Bool / Prevents entry in a different direction
        bool sideProtection = true;  // Bool / Prevents entry in any direction(-/+)
        double zeroLineTolerance = 0.0;  // Number / Prevents entry close to The Zero Line / Use 0 for disable
    };


    bool findEntry(std::vector<Candle>& chartData, std::vector<varMACD> MACDData, std::vector<varSuperTrend> superTrendData, std::vector<order::entry>& positions, order::entry defaultOrderSettings, entryProtection entryProtectionRules, order::entryProtection entryProtectionRules_order) {
        // Input Check
        if (chartData.empty() || MACDData.empty() || superTrendData.empty()) {
            return false;
        }
        if (MACDData.size() < chartData.size() || superTrendData.size() < chartData.size()) {
            return false;
        }


        double zeroLine = 0.0;


        int entryCandleIndex = -1;
        order::entry::direction entrySide;

        // With Histogram
        for (int i = static_cast<int>(MACDData.size()) - 1; i > 0; i--) {
            const auto& curr = MACDData[i];
            const auto& prev = MACDData[i - 1];

            if (curr.histogram > zeroLine && prev.histogram < zeroLine) {
                // Decline to Rist
                entrySide = order::entry::direction::Long;
                entryCandleIndex = i;


                break;
            } else if (curr.histogram < zeroLine && prev.histogram > zeroLine) {
                // Rise to Decline
                entrySide = order::entry::direction::Short;
                entryCandleIndex = i;


                break;
            }
        }

        // With MACD Lines
        // for (int i = static_cast<int>(MACDData.size()) - 1; i > 0; i--) {
        //     const auto& curr = MACDData[i];
        //     const auto& prev = MACDData[i - 1];

        //     if (curr.macdLine > curr.signalLine && prev.macdLine < prev.signalLine) {
        //         // Decline to Rist
        //         entrySide = order::entry::direction::Long;
        //         entryCandleIndex = i;


        //         break;
        //     } else if (curr.macdLine < curr.signalLine && prev.macdLine > prev.signalLine) {
        //         // Rise to Decline
        //         entrySide = order::entry::direction::Short;
        //         entryCandleIndex = i;


        //         break;
        //     }
        // }

        if (entryCandleIndex == -1) {
            return false;
        }


        // Entry Protection Rules
        if (entryProtectionRules.useProtectionRules) {
            varMACD checkCandleMACD;

            if (entryProtectionRules.checkCandle == entryProtection::EntryCandle) {
                checkCandleMACD = MACDData[entryCandleIndex];

            } else if (entryProtectionRules.checkCandle == entryProtection::CurrentCandle) {
                checkCandleMACD = MACDData.back();

            }

            if (entryProtectionRules.trendProtection) {
                if (superTrendData.back().trend == varSuperTrend::Up) {
                    if (entrySide == order::entry::direction::Short) {
                        return false;
                    }
                } else if (superTrendData.back().trend == varSuperTrend::Down) {
                    if (entrySide == order::entry::direction::Long) {
                        return false;
                    }
                } else {
                    writeLogFile({"WARNING", "MACD findEntry", "Could not get Trend data for \"entryProtectionRules.trendProtection\""});
                    return false;
                }
            }

            if (entryProtectionRules.sideProtection) {
                if (entrySide == order::entry::direction::Long) {
                    if (checkCandleMACD.macdLine > zeroLine || checkCandleMACD.signalLine > zeroLine) {
                        return false;
                    }
                } else if (entrySide == order::entry::direction::Short) {
                    if (zeroLine > checkCandleMACD.macdLine || zeroLine > checkCandleMACD.signalLine) {
                        return false;
                    }
                }
            }
            
            if (entryProtectionRules.zeroLineTolerance != 0) {
                if (std::abs(checkCandleMACD.macdLine) < zeroLine + entryProtectionRules.zeroLineTolerance || std::abs(checkCandleMACD.signalLine) < zeroLine + entryProtectionRules.zeroLineTolerance) {
                    return false;

                }
            }
        }


        order::entry newEntry;
        //newEntry.index = 0;
        newEntry.type = entrySide;
        newEntry.status = order::entry::result::Open;
        newEntry.signalReason = "S_MACD";
        newEntry.enteredCandle = chartData.back();
        newEntry.analizedCandle = chartData[entryCandleIndex];
        newEntry.quantity = defaultOrderSettings.quantity;
        newEntry.entryPrice = chartData.back().open;
        newEntry.TPPrice = defaultOrderSettings.TPPrice;
        newEntry.SLPrice = defaultOrderSettings.SLPrice;
        newEntry.riskReward = defaultOrderSettings.riskReward;
        newEntry.riskPercentage = defaultOrderSettings.riskPercentage;
        newEntry.entryIsOpen = false;

        if (order::addPosition(chartData, positions, newEntry, entryProtectionRules_order)) {
            writeLogFile({"INFO", "MACD findEntry", "New Entry opened"});
            return true;
        }
        return false;
    }

    #ifdef STRATEGY_STRATEGY_USE_TESTING
        bool featuretest(const std::string& exchange, const std::string& timeframe, order::entry defaultOrderSettings, entryProtection& entryProtectionRules, const order::entryProtection entryProtectionRules_order, settings_MACD settings_macd, settings_SuperTrend settings_supertrend, std::string getDataMethot = "websocket", bool useOpenCandles = false, const std::string controlTime = "30s") {  // getDataMethot = get/websocket/getUnlimited <time>
            std::vector<Candle> chartData;
            std::vector<order::entry> positions;
            std::string baseCurrency = exchange.substr(0, exchange.find("/"));  // Return character before "/" in "exchange"
            std::string quoteCurrency = exchange.substr(exchange.find("/") + 1);  // Return character after "/" in "exchange"
            const std::string apiAddr = "https://api.binance.com/api/v3/klines?symbol=" + baseCurrency + quoteCurrency + "&interval=" + timeframe + "&limit=" + "1000";
            int checkCount = 0;
            int networkErrorCount = 0;


            // Connect Websocket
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
                    chartData = getUnlimitedChartData(exchange, timeframe, getDataMethot.substr(getDataMethot.find("getUnlimited") + 1));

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
                    analyzeChart(chartData, {true, true, false, true});
                    std::vector<double> candleCloses;
                    for (const auto& c : chartData) {
                        candleCloses.push_back(c.close);
                    }
                    findEntry(chartData, analyzeWithMACD(candleCloses, settings_macd), findSuperTrend(chartData, settings_supertrend), positions, defaultOrderSettings, entryProtectionRules, entryProtectionRules_order);
                    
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

        std::string backtest(const std::string& exchange, const std::string& timeframe, const std::string& time, order::entry defaultOrderSettings, entryProtection& entryProtectionRules, order::entryProtection entryProtectionRules_order, settings_MACD settings_macd, settings_SuperTrend settings_supertrend) {
            std::vector<Candle> chartData;
            std::vector<Candle> backtestData;
            std::vector<order::entry> positions;
            std::string baseCurrency = exchange.substr(0, exchange.find("/"));  // Return character before "/" in "exchange"
            std::string quoteCurrency = exchange.substr(exchange.find("/") + 1);  // Return character after "/" in "exchange"
            int backtestCount = 0;
            int networkErrorCount = 0;


            chartData = getUnlimitedChartData(exchange, timeframe, time);
            if (chartData.empty()) {
                networkErrorCount++;
                writeLogFile({"ERROR", "MACD Backtest", "Network Error"});
            }
            chartData.pop_back();  // Remove the last Candle because the last Candle is open


            for (const auto& c : chartData) {
                // Load Chart Data to Backtest Data
                backtestData.push_back(c);


                // Analyze Chart
                {
                    analyzeChart(backtestData, {true, true, false, true});
                    std::vector<double> candleCloses;
                    for (const auto& c : backtestData) {
                        candleCloses.push_back(c.close);
                    }
                    findEntry(backtestData, analyzeWithMACD(candleCloses, settings_macd), findSuperTrend(backtestData, settings_supertrend), positions, defaultOrderSettings, entryProtectionRules, entryProtectionRules_order);
                    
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


            backtestCount = chartData.size();
            return order::returnStatus(positions, exchange, timeframe, entryProtectionRules_order.balance, backtestCount, networkErrorCount, 0, true);
        }

        
        struct parameters {
            settings_MACD settings_macd;
            settings_EMA settings_ema;
            settings_SuperTrend settings_supertrend;
            entryProtection entryProtectionRules_smacd;
        };

        parameters findBestParameters(std::vector<bool> analyzeType = {true, true, true, true}) {
            writeLogFile({"ERROR", "MACD findBestParameters", "findBestParameters function is unavailable."});
            exit(1);
            if (analyzeType[0]) {  // MACD Settings
                settings_MACD settings_macd;
            }

            if (analyzeType[1]) {  // EMA Settings

            }

            if (analyzeType[2]) {  // SuperTrend Settings

            }

            if (analyzeType[3]) {  // MACD Entry Protection Rules Settings

            }
        }
    #endif
}