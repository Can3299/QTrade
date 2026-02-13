#pragma once
#include <vector>

#include "ExtraLog.hpp"
#include "variable.h"
#include "order/order.hpp"
#include "analysis/indicators/I_MACD.hpp"
#include "analysis/indicators/I_SuperTrend.hpp"

#ifdef STRATEGY_USE_TESTING
    #include <iostream>
    #include <string>
    #include <thread>
    #include <algorithm>
    #include <utility>

    #define EXTRA_USE_TIME

    #include "network.hpp"
    #include "extra.hpp"
    #include "analysis/PriceAction.hpp"
    #include "SimpleMultiThread.hpp"
    #include "RandomEngine.hpp"
    #include "ASCIIColors.hpp"
#endif


extern ExtraLog StrategyLog;


// Strategy MACD
namespace sMACD {
    inline constexpr const char* name = "S_MACD";
    inline constexpr const char* developer = "QTrade";
    inline constexpr const char* version = "1.0.0";
    inline constexpr const char* lastUpdateTime = "2025-10-08";

    struct EntryProtection {
        enum CheckCandle {EntryCandle, CurrentCandle};

        bool useProtectionRules = true;
        CheckCandle checkCandle = CurrentCandle;
        bool trendProtection = true;  // Bool / Prevents entry in a different direction
        bool sideProtection = true;  // Bool / Prevents entry in any direction(-/+)
        double zeroLineTolerance = 0.0;  // Number / Prevents entry close to The Zero Line / Use 0 for disable
    };


    order::Entry findEntry(std::vector<Candle>& chartData, std::vector<VarMACD> MACDData, std::vector<VarSuperTrend> superTrendData, order::Entry defaultOrderSettings, EntryProtection entryProtectionRules, order::EntryProtection entryProtectionRules_order) {
        // Input Check
        if (chartData.empty() || MACDData.empty() || superTrendData.empty()) {
            return {};
        }
        if (MACDData.size() < chartData.size() || superTrendData.size() < chartData.size()) {
            return {};
        }


        order::Entry newOrder;
        int entryCandleIndex;
        double zeroLine = 0.0;


        // With Histogram
        for (int i = static_cast<int>(MACDData.size()) - 1; i > 0; i--) {
            const auto& curr = MACDData[i];
            const auto& prev = MACDData[i - 1];

            if (curr.histogram > zeroLine && prev.histogram < zeroLine) {
                // Decline to Rist
                newOrder.index = 0;  // Default
                newOrder.exchange = defaultOrderSettings.exchange;
                newOrder.direction = order::Entry::Direction::Long;
                newOrder.orderType = defaultOrderSettings.orderType;
                newOrder.status = defaultOrderSettings.status;
                newOrder.quantity = defaultOrderSettings.quantity;
                newOrder.entryPrice = chartData.back().open;
                newOrder.TPPrice = defaultOrderSettings.TPPrice;
                newOrder.SLPrice = defaultOrderSettings.SLPrice;
                newOrder.riskReward = defaultOrderSettings.riskReward;
                newOrder.riskPercentage = defaultOrderSettings.riskPercentage;
                newOrder.profitLoss = defaultOrderSettings.profitLoss;
                newOrder.openTimestamp = ((defaultOrderSettings.status == order::Entry::Result::Open) ? chartData[i].close_time : 0);
                newOrder.closeTimestamp = 0;
                newOrder.enteredCandle = chartData.back();
                newOrder.analizedCandle = chartData[i];
                newOrder.signalReason = "S_MACD";

                entryCandleIndex = i;


                break;
            } else if (curr.histogram < zeroLine && prev.histogram > zeroLine) {
                // Rise to Decline
                newOrder.index = 0;  // Default
                newOrder.exchange = defaultOrderSettings.exchange;
                newOrder.direction = order::Entry::Direction::Long;
                newOrder.orderType = defaultOrderSettings.orderType;
                newOrder.status = defaultOrderSettings.status;
                newOrder.quantity = defaultOrderSettings.quantity;
                newOrder.entryPrice = chartData.back().open;
                newOrder.TPPrice = defaultOrderSettings.TPPrice;
                newOrder.SLPrice = defaultOrderSettings.SLPrice;
                newOrder.riskReward = defaultOrderSettings.riskReward;
                newOrder.riskPercentage = defaultOrderSettings.riskPercentage;
                newOrder.profitLoss = defaultOrderSettings.profitLoss;
                newOrder.openTimestamp = ((defaultOrderSettings.status == order::Entry::Result::Open) ? chartData[i].close_time : 0);
                newOrder.closeTimestamp = 0;
                newOrder.enteredCandle = chartData.back();
                newOrder.analizedCandle = chartData[i];
                newOrder.signalReason = "S_MACD";

                entryCandleIndex = i;


                break;
            }
        }

        // With MACD Lines(Old)
        // for (int i = static_cast<int>(MACDData.size()) - 1; i > 0; i--) {
        //     const auto& curr = MACDData[i];
        //     const auto& prev = MACDData[i - 1];

        //     if (curr.macdLine > curr.signalLine && prev.macdLine < prev.signalLine) {
        //         // Decline to Rist
        //         entrySide = order::Entry::Direction::Long;
        //         entryCandleIndex = i;


        //         break;
        //     } else if (curr.macdLine < curr.signalLine && prev.macdLine > prev.signalLine) {
        //         // Rise to Decline
        //         entrySide = order::Entry::Direction::Short;
        //         entryCandleIndex = i;


        //         break;
        //     }
        // }

        if (newOrder.signalReason == "") {
            return {};
        }


        // Entry Protection Rules
        if (entryProtectionRules.useProtectionRules) {
            VarMACD checkCandleMACD;

            if (entryProtectionRules.checkCandle == EntryProtection::EntryCandle) {
                checkCandleMACD = MACDData[entryCandleIndex];

            } else if (entryProtectionRules.checkCandle == EntryProtection::CurrentCandle) {
                checkCandleMACD = MACDData.back();

            }

            if (entryProtectionRules.trendProtection) {
                if (superTrendData.back().trend == VarSuperTrend::Up) {
                    if (newOrder.direction == order::Entry::Direction::Short) {
                        return {};
                    }
                } else if (superTrendData.back().trend == VarSuperTrend::Down) {
                    if (newOrder.direction == order::Entry::Direction::Long) {
                        return {};
                    }
                } else {
                    StrategyLog.write({"WARNING", "sMACD findEntry", "Could not get Trend data for \"entryProtectionRules.trendProtection\""});
                    return {};
                }
            }

            if (entryProtectionRules.sideProtection) {
                if (newOrder.direction == order::Entry::Direction::Long) {
                    if (checkCandleMACD.macdLine > zeroLine || checkCandleMACD.signalLine > zeroLine) {
                        return {};
                    }
                } else if (newOrder.direction == order::Entry::Direction::Short) {
                    if (zeroLine > checkCandleMACD.macdLine || zeroLine > checkCandleMACD.signalLine) {
                        return {};
                    }
                }
            }
            
            if (entryProtectionRules.zeroLineTolerance != 0) {
                if (std::abs(checkCandleMACD.macdLine) < zeroLine + entryProtectionRules.zeroLineTolerance || std::abs(checkCandleMACD.signalLine) < zeroLine + entryProtectionRules.zeroLineTolerance) {
                    return {};

                }
            }
        }


        // if (order::addPosition(chartData, positions, newEntry, entryProtectionRules_order)) {
        //     StrategyLog.write({"INFO", "sMACD findEntry", "New Entry opened"});
        //     return true;
        // }
        return newOrder;
    }

    #ifdef STRATEGY_USE_TESTING
        bool featuretest(const std::string& exchange, const std::string& timeframe, order::Entry defaultOrderSettings, EntryProtection& entryProtectionRules, const order::EntryProtection entryProtectionRules_order, Settings_MACD settings_macd, Settings_SuperTrend settings_supertrend, std::string getDataMethot = "websocket", bool useOpenCandles = false, const std::string controlTime = "30s") {  // getDataMethot = get/websocket/getUnlimited <time>
            std::vector<Candle> chartData;
            std::vector<order::Entry> positions;
            std::string baseCurrency = exchange.substr(0, exchange.find("/"));  // Return character before "/" in "exchange"
            std::string quoteCurrency = exchange.substr(exchange.find("/") + 1);  // Return character after "/" in "exchange"
            const std::string apiAddr = "https://api.binance.com/api/v3/klines?symbol=" + baseCurrency + quoteCurrency + "&interval=" + timeframe + "&limit=" + "1000";
            int checkCount = 0;
            int networkErrorCount = 0;
            defaultOrderSettings.status = order::Entry::Result::Open;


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
                    order::Entry newEntry = findEntry(chartData, analyzeWithMACD(candleCloses, settings_macd), findSuperTrend(chartData, settings_supertrend), defaultOrderSettings, entryProtectionRules, entryProtectionRules_order);
                    if (newEntry.signalReason != "") {
                        order::addPosition(chartData, positions, newEntry, entryProtectionRules_order);
                    }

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

        std::vector<order::Entry> backtest(std::vector<Candle> chartData, order::Entry defaultOrderSettings, const EntryProtection& entryProtectionRules, const order::EntryProtection& entryProtectionRules_order, const Settings_MACD& settings_macd, const Settings_SuperTrend& settings_supertrend) {
            std::vector<Candle> backtestData;
            std::vector<order::Entry> positions;
            defaultOrderSettings.status = order::Entry::Result::Open;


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
                    order::Entry newEntry = findEntry(backtestData, analyzeWithMACD(candleCloses, settings_macd), findSuperTrend(backtestData, settings_supertrend), defaultOrderSettings, entryProtectionRules, entryProtectionRules_order);
                    if (newEntry.signalReason != "") {
                        order::addPosition(chartData, positions, newEntry, entryProtectionRules_order);
                    }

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


            return positions;
        }


        namespace optimization {
            struct Tree {
                order::Entry defaultOrderSettings;

                Settings_SuperTrend settings_supertrend;
                Settings_EMA settings_ema;
                Settings_MACD settings_macd;

                sMACD::EntryProtection entryProtectionRules_smacd;
                // order::EntryProtection entryProtectionRules_order;
            };

            struct Individual {
                struct Results {
                    std::vector<order::Entry> positions;
                    float winrate;
                    double balanceChange = 0.0;
                    float totalRR = 0.0f;
                    size_t totalTP = 0;
                    size_t totalSL = 0;
                    size_t fail = 0;
                };


                long long id = 0;
                int rank = 0;
                double crowding = 0.0;

                bool evaluated = false;

                Tree gen;
                std::vector<double> objs;  // multi-objectives

                Results result;
            };

            struct GenerationSettings {
                struct TreeSettings {
                    struct defaultOrderSettings {
                        bool change = false;

                        float maxRiskReward = 5.0f;
                        float minRiskReward = 1.0f;
                        float maxRiskPercentage = 2.0f;
                        float minRiskPercentage = 0.5f;
                    } defaultOrderSettings;

                    struct settings_supertrend {
                        bool change = false;

                        double maxFactor = 4.0;
                        double minFactor = 2.0;
                    } settings_supertrend;
                    struct settings_ema {
                        bool change = false;

                        int maxPeriod = 11;
                        int minPeriod = 7;
                    } settings_ema;
                    struct settings_macd {
                        bool change = false;

                        int maxFastLength = 16;
                        int minFastLength = 8;
                        int maxSlowLength = 30;
                        int minSlowLength = 22;
                        int maxSignalSmooth = 10;
                        int minSignalSmooth = 8;
                    } settings_macd;

                    struct entryProtectionRules_smacd {
                        bool change = false;

                        double maxZeroLineTolerance = 400.0;
                        double minZeroLineTolerance = 0.0;
                    } entryProtectionRules_smacd;
                };


                double pCrossover = 0.9;  // Probability to crossover
                double pMutateField = 0.08;  // Probability to mutate each field
                double pMutateNode = 0.3;  // Probability to mutate a node entirely

                Tree defaultTree;
                TreeSettings treeSettings;
            };


            #define NUMOBJECTIVES 2
            struct Evaluator {
                std::vector<Candle> defaultChartData;
                const order::Entry& defaultOrderSettings;
                const order::EntryProtection defaultEntryProtectionRules_order;


                Evaluator (const std::vector<Candle>& chartData, const order::Entry& defaultOrderSettings, const order::EntryProtection& entryProtectionRules_order) : defaultChartData(chartData), defaultOrderSettings(defaultOrderSettings), defaultEntryProtectionRules_order(entryProtectionRules_order) {

                }


                std::vector<double> operator()(Individual& tree) {
                    std::vector<double> output(NUMOBJECTIVES);
                    double sum = 0.0;  // objectives0  maximize
                    double penalty = 0.0;  // objectives1  minimize

                    double startBalance = 100.0;

                    tree.result.positions = backtest(defaultChartData, defaultOrderSettings, tree.gen.entryProtectionRules_smacd, defaultEntryProtectionRules_order, tree.gen.settings_macd, tree.gen.settings_supertrend);


                    {
                        for (const auto& position : tree.result.positions) {
                            tree.result.balanceChange += position.profitLoss;

                            switch (position.status) {
                            case order::Entry::Result::Wait:
                                break;

                            case order::Entry::Result::Open:
                                break;
                            
                            case order::Entry::Result::TP:
                                tree.result.totalRR += position.riskReward;
                                tree.result.totalTP++;
                                break;

                            case order::Entry::Result::SL:
                                tree.result.totalRR -= position.riskPercentage;
                                tree.result.totalSL++;
                                break;

                            case order::Entry::Result::Close:
                                break;

                            case order::Entry::Result::Fail:
                                tree.result.balanceChange -= position.profitLoss;
                                tree.result.fail++;
                                break;
                            
                            case order::Entry::Result::ExitFail:
                                tree.result.balanceChange -= position.profitLoss;
                                tree.result.fail++;
                                break;
                            }
                        }

                        tree.result.winrate = (static_cast<float>(tree.result.totalTP) * 100.0f) / tree.result.positions.size();


                        if (tree.result.winrate > 0) {
                            sum += tree.result.winrate * 1.25;
                        } else {
                            penalty -= tree.result.winrate * 1.25;
                        }

                        if (tree.result.balanceChange > 0) {
                            sum += tree.result.balanceChange;
                        } else {
                            penalty -= tree.result.balanceChange;
                        }

                        if (tree.result.totalRR > 0) {
                            sum += tree.result.totalRR / 0.75;
                        } else {
                            penalty -= tree.result.totalRR / 0.75;
                        }

                        sum += tree.result.totalTP * defaultOrderSettings.riskReward;
                        penalty -= tree.result.totalSL * defaultOrderSettings.riskPercentage;
                        if ((tree.result.totalTP - tree.result.totalSL) < 0) {
                            penalty -= tree.result.totalSL;
                        }
                    }


                    output[0] = sum;
                    output[1] = penalty;
                    return output;
                }
            };

            class GeneticOperators {
                private:
                    Random& randomEngine;

                    // Probabilities
                    double pCrossover;  // Probability to crossover
                    double pMutateField;  // Probability to mutate each field
                    double pMutateNode;  // Probability to mutate a node entirely

                public:
                    GeneticOperators(Random& randomEngine, double probCrossover = 0.9, double probMutateField = 0.08, double probMutateNode = 0.3) : randomEngine(randomEngine), pCrossover(probCrossover), pMutateField(probMutateField), pMutateNode(probMutateNode) {

                    }


                    // Crossover: node-wise uniform crossover (swap whole node with prob 0.5)
                    inline Tree crossover(const Tree& a, const Tree& b, const GenerationSettings::TreeSettings& settings) {
                        Tree output = a;

                        if (randomEngine.getDoubleNormal() < 0.5 && settings.defaultOrderSettings.change) {output.defaultOrderSettings = b.defaultOrderSettings;}
                        if (randomEngine.getDoubleNormal() < 0.5 && settings.settings_supertrend.change) {output.settings_supertrend = b.settings_supertrend;}
                        if (randomEngine.getDoubleNormal() < 0.5 && settings.settings_ema.change) {output.settings_ema = b.settings_ema;}
                        if (randomEngine.getDoubleNormal() < 0.5 && settings.settings_macd.change) {output.settings_macd = b.settings_macd;}
                        if (randomEngine.getDoubleNormal() < 0.5 && settings.entryProtectionRules_smacd.change) {output.entryProtectionRules_smacd = b.entryProtectionRules_smacd;}


                        return output;
                    }

                    // Mutations tuned per-field
                    inline Tree mutate(Tree input, const GenerationSettings::TreeSettings& settings) {
                        if (settings.defaultOrderSettings.change) {
                            if (randomEngine.getDoubleNormal() < pMutateNode) {
                                //output.defaultOrderSettings.exchange = ;
                                //output.defaultOrderSettings.status = ;
                                //output.defaultOrderSettings.quantity = ;
                                //output.defaultOrderSettings.entryPrice = ;
                                //output.defaultOrderSettings.TPPrice = ;
                                //output.defaultOrderSettings.SLPrice = ;
                                input.defaultOrderSettings.riskReward = randomEngine.getRangeUni(settings.defaultOrderSettings.minRiskReward, settings.defaultOrderSettings.maxRiskReward);
                                input.defaultOrderSettings.riskPercentage = randomEngine.getRangeUni(settings.defaultOrderSettings.minRiskPercentage, settings.defaultOrderSettings.maxRiskPercentage);
                            } else {
                                //if (randomEngine.getDoubleNormal() < pMutateField) {output.defaultOrderSettings.exchange = ;}
                                //if (randomEngine.getDoubleNormal() < pMutateField) {output.defaultOrderSettings.status = ;}
                                //if (randomEngine.getDoubleNormal() < pMutateField) {output.defaultOrderSettings.quantity = ;}
                                //if (randomEngine.getDoubleNormal() < pMutateField) {output.defaultOrderSettings.entryPrice = ;}
                                //if (randomEngine.getDoubleNormal() < pMutateField) {output.defaultOrderSettings.TPPrice = ;}
                                //if (randomEngine.getDoubleNormal() < pMutateField) {output.defaultOrderSettings.SLPrice = ;}
                                if (randomEngine.getDoubleNormal() < pMutateField) {input.defaultOrderSettings.riskReward += std::clamp(input.defaultOrderSettings.riskReward + randomEngine.getNormalGuss((settings.defaultOrderSettings.maxRiskReward + settings.defaultOrderSettings.minRiskReward) / 2.0f, (settings.defaultOrderSettings.maxRiskReward - settings.defaultOrderSettings.minRiskReward) / 6.0f), settings.defaultOrderSettings.minRiskReward, settings.defaultOrderSettings.maxRiskReward);}
                                if (randomEngine.getDoubleNormal() < pMutateField) {input.defaultOrderSettings.riskPercentage += std::clamp(input.defaultOrderSettings.riskPercentage + randomEngine.getNormalGuss((settings.defaultOrderSettings.maxRiskPercentage + settings.defaultOrderSettings.minRiskPercentage) / 2.0f, (settings.defaultOrderSettings.maxRiskPercentage - settings.defaultOrderSettings.minRiskPercentage) / 6.0f), settings.defaultOrderSettings.minRiskPercentage, settings.defaultOrderSettings.maxRiskPercentage);}
                            }
                        }

                        if (settings.settings_supertrend.change) {
                            if (randomEngine.getDoubleNormal() < pMutateNode) {
                                input.settings_supertrend.factor = randomEngine.getRangeUni(settings.settings_supertrend.minFactor, settings.settings_supertrend.maxFactor);
                            } else {
                                
                                if (randomEngine.getDoubleNormal() < pMutateField) {input.settings_supertrend.factor += std::clamp(input.settings_supertrend.factor + randomEngine.getNormalGuss((settings.settings_supertrend.maxFactor + settings.settings_supertrend.minFactor) / 2.0f, (settings.settings_supertrend.maxFactor - settings.settings_supertrend.minFactor) / 6.0f), settings.settings_supertrend.minFactor, settings.settings_supertrend.maxFactor);}
                            }
                        }

                        if (settings.settings_ema.change) {
                            if (randomEngine.getDoubleNormal() < pMutateNode) {
                                input.settings_ema.period = randomEngine.getRangeUniInt(settings.settings_ema.minPeriod, settings.settings_ema.maxPeriod);
                            } else {
                                if (randomEngine.getDoubleNormal() < pMutateField) {input.settings_ema.period += std::clamp(input.settings_ema.period + randomEngine.getNormalGussInt((settings.settings_ema.maxPeriod + settings.settings_ema.minPeriod) / 2, (settings.settings_ema.maxPeriod - settings.settings_ema.minPeriod) / 6), settings.settings_ema.minPeriod, settings.settings_ema.maxPeriod);}
                            }
                        }

                        if (settings.settings_macd.change) {
                            if (randomEngine.getDoubleNormal() < pMutateNode) {
                                input.settings_macd.fastLength = randomEngine.getRangeUniInt(settings.settings_macd.minFastLength, settings.settings_macd.maxFastLength);
                                input.settings_macd.slowLength = randomEngine.getRangeUniInt(settings.settings_macd.minSlowLength, settings.settings_macd.maxSlowLength);
                                input.settings_macd.signalSmooth = randomEngine.getRangeUniInt(settings.settings_macd.minSignalSmooth, settings.settings_macd.maxSignalSmooth);
                            } else {
                                if (randomEngine.getDoubleNormal() < pMutateField) {input.settings_macd.fastLength += std::clamp(input.settings_macd.fastLength + randomEngine.getNormalGussInt((settings.settings_macd.maxFastLength + settings.settings_macd.minFastLength) / 2, (settings.settings_macd.maxFastLength - settings.settings_macd.minFastLength) / 6), settings.settings_macd.minFastLength, settings.settings_macd.maxFastLength);}
                                if (randomEngine.getDoubleNormal() < pMutateField) {input.settings_macd.slowLength += std::clamp(input.settings_macd.slowLength + randomEngine.getNormalGussInt((settings.settings_macd.maxSlowLength + settings.settings_macd.minSlowLength) / 2, (settings.settings_macd.maxSlowLength - settings.settings_macd.minSlowLength) / 6), settings.settings_macd.minSlowLength, settings.settings_macd.maxSlowLength);}
                                if (randomEngine.getDoubleNormal() < pMutateField) {input.settings_macd.signalSmooth += std::clamp(input.settings_macd.signalSmooth + randomEngine.getNormalGussInt((settings.settings_macd.maxSignalSmooth + settings.settings_macd.minSignalSmooth) / 2, (settings.settings_macd.maxSignalSmooth - settings.settings_macd.minSignalSmooth) / 6), settings.settings_macd.minSignalSmooth, settings.settings_macd.maxSignalSmooth);}
                            }
                        }

                        if (settings.entryProtectionRules_smacd.change) {
                            if (randomEngine.getDoubleNormal() < pMutateNode) {
                                //output.entryProtectionRules_smacd.useProtectionRules = randomEngine.getRangeUniInt(0, 1);
                                input.entryProtectionRules_smacd.checkCandle = static_cast<EntryProtection::CheckCandle>(randomEngine.getRangeUniInt(0, 1));
                                input.entryProtectionRules_smacd.trendProtection = randomEngine.getRangeUniInt(0, 1);
                                input.entryProtectionRules_smacd.sideProtection = randomEngine.getRangeUniInt(0, 1);
                                input.entryProtectionRules_smacd.zeroLineTolerance = randomEngine.getRangeUni(settings.entryProtectionRules_smacd.minZeroLineTolerance, settings.entryProtectionRules_smacd.maxZeroLineTolerance);
                            } else {
                                //if (randomEngine.getDoubleNormal() < pMutateField) {output.entryProtectionRules_smacd.useProtectionRules = randomEngine.getRangeUniInt(0, 1);}
                                if (randomEngine.getDoubleNormal() < pMutateField) {input.entryProtectionRules_smacd.checkCandle = static_cast<EntryProtection::CheckCandle>(randomEngine.getRangeUniInt(0, 1));}
                                if (randomEngine.getDoubleNormal() < pMutateField) {input.entryProtectionRules_smacd.trendProtection = randomEngine.getRangeUniInt(0, 1);}
                                if (randomEngine.getDoubleNormal() < pMutateField) {input.entryProtectionRules_smacd.sideProtection = randomEngine.getRangeUniInt(0, 1);}
                                if (randomEngine.getDoubleNormal() < pMutateField) {input.entryProtectionRules_smacd.zeroLineTolerance += std::clamp(input.entryProtectionRules_smacd.zeroLineTolerance + randomEngine.getNormalGuss((settings.entryProtectionRules_smacd.maxZeroLineTolerance + settings.entryProtectionRules_smacd.minZeroLineTolerance) / 2.0f, (settings.entryProtectionRules_smacd.maxZeroLineTolerance - settings.entryProtectionRules_smacd.minZeroLineTolerance) / 6.0f), settings.entryProtectionRules_smacd.minZeroLineTolerance, settings.entryProtectionRules_smacd.maxZeroLineTolerance);}
                            }
                        }


                        return input;
                    }

                    // Create a random individual (reasonable ranges)
                    inline Tree randomTree(const GenerationSettings::TreeSettings& settings, const Tree& defaults = {}) {
                        Tree output = defaults;

                        if (settings.defaultOrderSettings.change) {
                            //output.defaultOrderSettings.exchange = ;
                            //output.defaultOrderSettings.status = ;
                            //output.defaultOrderSettings.quantity = ;
                            //output.defaultOrderSettings.entryPrice = ;
                            //output.defaultOrderSettings.TPPrice = ;
                            //output.defaultOrderSettings.SLPrice = ;
                            output.defaultOrderSettings.riskReward = randomEngine.getRangeUni(settings.defaultOrderSettings.minRiskReward, settings.defaultOrderSettings.maxRiskReward);
                            output.defaultOrderSettings.riskPercentage = randomEngine.getRangeUni(settings.defaultOrderSettings.minRiskPercentage, settings.defaultOrderSettings.maxRiskPercentage);
                        }

                        if (settings.settings_supertrend.change) {
                            output.settings_supertrend.factor = randomEngine.getRangeUni(settings.settings_supertrend.minFactor, settings.settings_supertrend.maxFactor);
                        }

                        if (settings.settings_ema.change) {
                            output.settings_ema.period = randomEngine.getRangeUniInt(settings.settings_ema.minPeriod, settings.settings_ema.maxPeriod);
                        }

                        if (settings.settings_macd.change) {
                            output.settings_macd.fastLength = randomEngine.getRangeUniInt(settings.settings_macd.minSignalSmooth, settings.settings_macd.maxSignalSmooth);
                            output.settings_macd.slowLength = randomEngine.getRangeUniInt(settings.settings_macd.minSlowLength, settings.settings_macd.maxSlowLength);
                            output.settings_macd.signalSmooth = randomEngine.getRangeUniInt(settings.settings_macd.minSignalSmooth, settings.settings_macd.maxSignalSmooth);
                        }

                        if (settings.entryProtectionRules_smacd.change) {
                            //output.entryProtectionRules_smacd.useProtectionRules = randomEngine.getRangeUniInt(0, 1);
                            output.entryProtectionRules_smacd.checkCandle = static_cast<EntryProtection::CheckCandle>(randomEngine.getRangeUniInt(0, 1));
                            output.entryProtectionRules_smacd.trendProtection = randomEngine.getRangeUniInt(0, 1);
                            output.entryProtectionRules_smacd.sideProtection = randomEngine.getRangeUniInt(0, 1);
                            output.entryProtectionRules_smacd.zeroLineTolerance = randomEngine.getRangeUni(settings.entryProtectionRules_smacd.minZeroLineTolerance, settings.entryProtectionRules_smacd.maxZeroLineTolerance);
                        }


                        return output;
                    }
            };

            // NSGA-II Core (Fast Nondominated Sort)
            // https://pymoo.org/algorithms/moo/nsga2.html
            class NSGA2 {
                private:
                    Random& randomEngine;
                    GeneticOperators genOperators;

                    size_t populationSize;
                    size_t maxGeneration;

                    double pCrossover;  // Probability to crossover
                    double pMutateField;  // Probability to mutate each field
                    double pMutateNode;  // Probability to mutate a node entirely

                public:
                    NSGA2(Random& randomEngine, size_t populationSize, size_t maximumGeneration, double probCrossover = 0.9, double probMutateField = 0.08, double probMutateNode = 0.3) : randomEngine(randomEngine), populationSize(populationSize), pMutateField(probMutateField), pMutateNode(probMutateNode), genOperators(randomEngine, probCrossover, probMutateField, probMutateNode) {

                    }

                    // Evaluate whole population using Eval functor
                    template<typename Eval> std::vector<Individual> evaluatePopulation(std::vector<Individual> population, Eval& eval) {
                        for (auto& ind : population) {
                            ind.objs = eval(ind);
                            ind.evaluated = true;
                        }


                        return population;
                    }

                    inline bool dominates(const std::vector<double>& a, const std::vector<double>& b) {
                        // Dominance: returns true if a dominates b (we assume higher is better for all objectives).
                        for (size_t i = 0; i < NUMOBJECTIVES; i++) {
                            if (a[i] < b[i]) {return false;}
                            if (a[i] > b[i]) {return true;}
                        }


                        return false;
                    }

                    // Fast nondominated sort -> returns paretoFronts (vector of vector<int> indices)
                    std::vector<std::vector<int>> fastNonDominatedSort(const std::vector<Individual>& population) {
                        size_t popSize = population.size();
                        std::vector<std::vector<int>> paretoFronts;
                        std::vector<std::vector<int>> dominatesList(popSize);
                        std::vector<int> dominatedCount(popSize, 0);
                        paretoFronts.emplace_back();


                        for (size_t i = 0; i < popSize; i++) {
                            for (size_t x = 0; x < popSize; x++) if (i != x) {
                                bool i_dominates_x = dominates(population[i].objs, population[x].objs);
                                bool x_dominates_i = dominates(population[x].objs, population[i].objs);

                                if (i_dominates_x) {
                                    dominatesList[i].push_back(x);
                                } else if (x_dominates_i) {
                                    dominatedCount[i]++;
                                }
                            }

                            if (dominatedCount[i] == 0) {
                                // Rank 0
                                paretoFronts[0].push_back(i);
                            }
                        }

                        int i = 0;
                        while (!paretoFronts[i].empty()) {
                            std::vector<int> nextFronts;


                            for (auto x : paretoFronts[i]) {
                                for (auto y : dominatesList[x]) {
                                    dominatedCount[y]--;

                                    if (dominatedCount[y] == 0) {
                                        nextFronts.push_back(y);
                                    }
                                }
                            }


                            i++;
                            if (!nextFronts.empty()) {
                                paretoFronts.push_back(std::move(nextFronts));
                            } else {
                                break;
                            }
                        }


                        return paretoFronts;
                    }

                    // Crowding distance assignment on a front (indices into population)
                    void assignCrowdingDistance(std::vector<Individual>& population, std::vector<int>& front) {
                        // Input Check
                        if (front.size() <= 0) {
                            return;
                        }


                        // Reset crowding for all individuals in front
                        for (int c : front) {
                            population[c].crowding = 0.0;
                        }

                        // Crowding calculation
                        for (size_t objIndex = 0; objIndex < NUMOBJECTIVES; objIndex++) {
                            std::sort(front.begin(), front.end(), [&](int a, int b) {   // Sort the front according to the Objective value (from the small to the large)
                                return population[a].objs[objIndex] < population[b].objs[objIndex];
                            });

                            population[front.front()].crowding = std::numeric_limits<double>::infinity();
                            population[front.back()].crowding = std::numeric_limits<double>::infinity();
                            double fMin  = population[front.front()].objs[objIndex];
                            double fMax = population[front.back()].objs[objIndex];

                            if (fMax - fMin <= 0.0) {
                                continue;
                            }

                            for (size_t i = 1; i + 1 < front.size(); i++) {
                                double& prev = population[front[i - 1]].objs[objIndex];
                                double& next = population[front[i + 1]].objs[objIndex];

                                population[front[i]].crowding += (next - prev) / (fMax - fMin);
                            }
                        }


                        return;
                    }

                    // Binary tournament based on rank then crowding (select from population indices)
                    int tournamentSelection(const std::vector<Individual>& population) {
                        int a = randomEngine.getRangeUniInt(0, static_cast<int>(population.size() - 1));
                        int b = randomEngine.getRangeUniInt(0, static_cast<int>(population.size() - 1));


                        if (population[a].rank < population[b].rank) {
                            return a;
                        }

                        if (population[b].rank < population[a].rank) {
                            return b;
                        }


                        if (population[a].crowding > population[b].crowding) {
                            return a;
                        } else {
                            return b;
                        }
                    }


                    template<typename Eval> Individual run(Eval eval, const GenerationSettings::TreeSettings treeSettings = {}, const Tree& defaultTree = {}) {
                        std::vector<Individual> population;
                        long long globalIdCounter = 0;
                        population.reserve(populationSize);


                        for (size_t i = 0; i < populationSize; i++) {
                            Individual ind;

                            ind.id = globalIdCounter++;
                            ind.evaluated = false;
                            ind.gen = genOperators.randomTree(treeSettings, defaultTree);
                            ind.objs.assign(NUMOBJECTIVES, 0.0);

                            population.push_back(std::move(ind));
                        }

                        population = evaluatePopulation(population, eval);

                        // Generations
                        for (size_t gen = 0; gen < maxGeneration; gen++) {
                            std::vector<Individual> offspring;
                            offspring.reserve(populationSize);


                            // Creating a new generation by choosing parents from the current population
                            for (size_t i = 0; i < populationSize; i++) {
                                // Parent selection
                                int parent1 = tournamentSelection(population);
                                int parent2 = tournamentSelection(population);

                                // Crossover
                                Individual child;
                                if (randomEngine.getDoubleNormal() < pCrossover) {
                                    child.gen = genOperators.crossover(population[parent1].gen, population[parent2].gen, treeSettings);
                                } else {
                                    child.gen = population[parent1].gen;
                                }

                                // Mutation
                                if (randomEngine.getDoubleNormal() < (pMutateField + pMutateNode) / 2) {
                                    child.gen = genOperators.mutate(child.gen, treeSettings);
                                }

                                child.id = globalIdCounter++;
                                child.evaluated = false;
                                child.objs.assign(NUMOBJECTIVES, 0.0);


                                offspring.push_back(std::move(child));
                            }

                            // Evaluate offspring
                            offspring = evaluatePopulation(offspring, eval);


                            // Combine populations (size 2N)
                            std::vector<Individual> combined;
                            std::vector<Individual> newPopulation;
                            combined.reserve(population.size() + offspring.size());
                            newPopulation.reserve(populationSize);

                            for (auto& c : population) {combined.push_back(std::move(c));}
                            for (auto& c : offspring) {combined.push_back(std::move(c));}

                            auto fronts = fastNonDominatedSort(combined);

                            
                            size_t fidx = 0;
                            while (newPopulation.size() < populationSize && fidx < fronts.size()) {
                                auto& front = fronts[fidx];

                                assignCrowdingDistance(combined, front);

                                sort(front.begin(), front.end(), [&](int a, int b) {
                                    return combined[a].crowding > combined[b].crowding;
                                });


                                for (const auto& id : front) {
                                    if (newPopulation.size() < populationSize) {
                                        combined[id].rank = fidx;
                                        newPopulation.push_back(std::move(combined[id]));
                                    } else {
                                        break;
                                    }
                                }
                                fidx++;
                            }


                            population.swap(newPopulation);

                            // if ((gen + 1) % std::max<size_t>(1, maxGeneration / 10) == 0) {
                            //     double best = -std::numeric_limits<double>::infinity();

                            //     for (auto& ind : population) {
                            //         best = std::max(best, ind.objs[0]);
                            //     }
                            //     std::cout << "Gen: [" << gen + 1 << "/" << maxGeneration << "] Best obj0: " << best << std::endl; 
                            // }
                        }


                        // After run: return best individual by rank=0 & crowding highest (or best objective)
                        // find first front (rank 0)
                        Individual best = population.front();
                        for (const auto &ind: population) {
                            if (ind.rank < best.rank) {
                                best = ind; best.rank = ind.rank;
                            } else if (ind.rank == best.rank) {
                                // tie-breaker: compare crowding
                                if (ind.crowding > best.crowding) {
                                    best = ind;
                                }
                            }


                            // if (ind.objs[0] > best.objs[0]) {
                            //     best = ind;
                            // }
                        }
                        return best;
                    }

            };


            std::vector<Individual> findBestParameters(const std::string& exchange, const std::string& timeframe, const std::string& backtestTime, const size_t& populationSize, const size_t generationSize, const order::EntryProtection& entryProtectionRules_order, GenerationSettings generationSettings = {}, ThreadPool pool = ThreadPool(getCPUCores())) {
                std::vector<Individual> output;
                output.resize(pool.threads);

                const std::vector<Candle> chartData = getUnlimitedChartData(exchange, timeframe, backtestTime);


                #ifdef ENABLE_MULTI_THREAD
                    std::vector<size_t> populationChunk(pool.threads, populationSize / pool.threads);
                    std::vector<size_t> generationChunk(pool.threads, generationSize / pool.threads);

                    populationChunk.back() += populationSize % pool.threads;
                    generationChunk.back() += generationSize % pool.threads;


                    for (size_t t = 0; t < pool.threads; t++) {
                        Random randomEngine(std::random_device);

                        pool.enqueue([t, &output, chartData, populationChunk, generationChunk, generationSettings, entryProtectionRules_order]() {
                            Random randomEngine;
                            NSGA2 optimizer(randomEngine, populationChunk[t], generationChunk[t], generationSettings.pCrossover, generationSettings.pMutateField, generationSettings.pMutateNode);

                            auto eval = Evaluator(chartData, generationSettings.defaultTree.defaultOrderSettings, entryProtectionRules_order);


                            output[t] = optimizer.run(eval, generationSettings.treeSettings, generationSettings.defaultTree);
                        });
                    }


                    return output;
                #else
                    #warning WARNING  sMACD findBestParameters: This functin This function requires "SimpleMultiThread.hpp", please use "#define ENABLE_MULTI_THREAD".
                #endif
            }
        }
    #endif
}