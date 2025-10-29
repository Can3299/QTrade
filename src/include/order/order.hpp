#pragma once
#include <cstdlib>
#include <limits>
#include <random>
#include <vector>
#include <string>
#include <cmath>

#include "variable.h"
#include "ExtraLog.hpp"


namespace order {
    struct entry {
        enum direction {Long, Short};
        enum result {Open, Close, TP, SL, Fail, Exitfail};

        size_t index = 0;
        direction type;
        result status;
        std::string signalReason = "";  // Reason for Entry

        Candle enteredCandle;
        Candle analizedCandle;
        //string orderIndex = "OR_" + index;  // Virtual
        //string tpIndex = "TP_" + index;  // Virtual
        //string slIndex = "SL_" + index;  // Virtual

        double quantity;
        double entryPrice;
        double TPPrice;
        double SLPrice;
        float riskReward = 2.0f;
        float riskPercentage = 1.0f;

        bool entryIsOpen = false;  // The entry with Real Money 

        bool operator<(const entry& other) const{
            return index < other.index;
        }
    };

    struct entryProtection {
        enum SameEntryCheckType {Type, SignalReason, EntryPrice, TPPrice, SLPrice, AnalizedCandleIndex, AnalizedCandeOpenTime, AnalizedCandeCloseTime, EnteredCandleIndex, EnteredCandeOpenTime, EnteredCandeCloseTime};
        enum RiskCalculation {Balance, Margin};

        RiskCalculation riskCalculationUnit = RiskCalculation::Balance;
        double balance = 0.0;
        double margin = 0.0;
        double quantityStepSize = 0.0;  // Step size to be able to open a transaction
        bool insufficientFullMargin = false;  // If the margin is insufficient, the transaction will be opened with full margin.



        bool useProtectionRules = true;
        bool checkInputs = true;
        bool checkOrder = true;
        std::vector<entry::direction> entrySuitableDirections = {entry::direction::Long, entry::direction::Short};
        std::vector<SameEntryCheckType> sameEntry = {EnteredCandeOpenTime, EnteredCandeCloseTime};
        size_t pastEntryProtection = 4;  // Candle / Prevents it from taking a previously established entry./ Use 0 for disable
        size_t stopSeries = 10;  // Stops, stop after stop(Default 10, Use 0 to Close)
    };


    bool addPosition(const std::vector<Candle>& chartData, std::vector<entry>& positions, const entry& orderInformation, const entryProtection& entryProtectionRules) {  // Success or Fail
        // Input Check
        if (chartData.empty()) {
            writeLogFile({"WARNING", "ORDER addPosition", "chartData ise empty."});
            return false;
        }

        if (orderInformation.analizedCandle.index == 0 || orderInformation.enteredCandle.index == 0) {
            writeLogFile({"WARNING", "ORDER addPosition", "\"orderInfo.analizedCandleIndex\" was not assigned or was given as \"0\"."});
            return false;
        }


        entry order = orderInformation;
        if (entryProtectionRules.useProtectionRules && entryProtectionRules.checkInputs) {
            if (positions.empty()) {
                order.index = 0;
            } else {
                order.index = positions.back().index + 1;
            }

            // Check Risk Reward
            if (order.riskReward == 0.0f) {
                order.riskReward = 2.0f;

            }

            // Check Risk Percentage
            if (order.riskPercentage == 0.0f) {
                order.riskPercentage = 1.0f;

            }

            // Set Entered Candle Index
            if (order.enteredCandle.index == 0) {
                order.enteredCandle.index = chartData.back().index;

            }

            // Set EntryPrice
            if (order.entryPrice == 0.0) {
                order.entryPrice = chartData.back().open;

            }

            // Set Stop Price
            if (order.SLPrice == 0.0) {
                for (int i = static_cast<int>(chartData.size()) - 1; i > 0; i--) {
                    if (chartData[i].feature.count((orderInformation.type == entry::direction::Long) ? "SwingLow" : "SwingHigh")) {
                        if (orderInformation.type == entry::direction::Long) {
                            // Swing Low
                            order.SLPrice = chartData[i].low;
                        } else if (orderInformation.type == entry::direction::Short) {
                            // Swing High
                            order.SLPrice = chartData[i].high;
                        }


                        break;
                    }
                }
            }

            // Set Take Profit Price
            if (order.TPPrice == 0.0) {
                if (orderInformation.type == entry::direction::Long) {
                    order.TPPrice = order.entryPrice + ((order.entryPrice - order.SLPrice) * order.riskReward);
                } else if (orderInformation.type == entry::direction::Short) {
                    order.TPPrice = order.entryPrice - ((order.SLPrice - order.entryPrice) * order.riskReward);
                }
            }

            // Set Quantity
            if (order.quantity == 0.0) {
                double riskCalculationUnit;
                if (entryProtectionRules.riskCalculationUnit == entryProtection::RiskCalculation::Balance) {
                    riskCalculationUnit = entryProtectionRules.balance;

                } else if (entryProtectionRules.riskCalculationUnit == entryProtection::RiskCalculation::Margin) {
                    riskCalculationUnit = entryProtectionRules.margin;

                } else {  // Default
                    riskCalculationUnit = entryProtectionRules.balance;

                }


                if (entryProtectionRules.quantityStepSize != 0.0) {
                    order.quantity = floor(((riskCalculationUnit * (order.riskPercentage / 100)) / std::abs(order.entryPrice - order.SLPrice)) / entryProtectionRules.quantityStepSize) * entryProtectionRules.quantityStepSize;

                } else {
                    order.quantity = (riskCalculationUnit * (order.riskPercentage / 100)) / std::abs(order.entryPrice - order.SLPrice);

                }
            }
        }


        if (entryProtectionRules.insufficientFullMargin) {
            if (entryProtectionRules.margin < order.quantity * order.entryPrice) {
                // Margin Insufficient
                if (entryProtectionRules.quantityStepSize != 0.0) {
                    order.quantity = floor((entryProtectionRules.margin / order.entryPrice) / entryProtectionRules.quantityStepSize) * entryProtectionRules.quantityStepSize;
                
                } else {
                    order.quantity = entryProtectionRules.margin / order.entryPrice;

                }
            }
        }


        // Check Order
        if (entryProtectionRules.useProtectionRules && entryProtectionRules.checkOrder) {
            if (orderInformation.type == entry::direction::Long) {
                if (order.TPPrice <= order.entryPrice) {
                    writeLogFile({"WARNING", "ORDER addPosition", "\"order.TPPrice\" could not set truly"});
                    return false;

                }

                if (order.SLPrice >= order.entryPrice) {
                    writeLogFile({"WARNING", "ORDER addPosition", "\"order.SLPrice\" could not set truly"});
                    return false;

                }
            } else if (orderInformation.type == entry::direction::Short) {
                if (order.TPPrice >= order.entryPrice) {
                    writeLogFile({"WARNING", "ORDER addPosition", "\"order.TPPrice\" could not set truly"});
                    return false;

                }

                if (order.SLPrice <= order.entryPrice) {
                    writeLogFile({"WARNING", "ORDER addPosition", "\"order.SLPrice\" could not set truly"});
                    return false;

                }
            }

            if (order.quantity == 0.0) {
                writeLogFile({"WARNING", "ORDER addPosition", "\"order.quantity\" could not set truly"});
                return false;
            }
        }


        // Entry Protection Rules
        if (entryProtectionRules.useProtectionRules) {
            if (!entryProtectionRules.entrySuitableDirections.empty()) {
                bool isEntrySuitable = false;
                for (const auto c : entryProtectionRules.entrySuitableDirections) {
                    if (order.type == c) {
                        isEntrySuitable = true;
                    }
                }

                if (!isEntrySuitable) {
                    writeLogFile({"WARNING", "ORDER addPosition", "The position does not comply with \"entryProtectionRules.entrySuitableDirections\"."});
                    return false;
                }
            }

            if (!entryProtectionRules.sameEntry.empty() && !positions.empty()) {
                if (positions.back().signalReason == order.signalReason) {
                    bool passed = true;


                    for (const auto& c : entryProtectionRules.sameEntry) {
                        if (c == entryProtection::Type) {
                            if (positions.back().type == order.type) {
                                passed = false;

                            }
                        } else if (c == entryProtection::SignalReason) {
                            if (positions.back().signalReason == order.signalReason) {
                                passed = false;

                            }
                        } else if (c == entryProtection::EntryPrice) {
                            if (positions.back().entryPrice == order.entryPrice) {
                                passed = false;

                            }
                        } else if (c == entryProtection::TPPrice) {
                            if (positions.back().TPPrice == order.TPPrice) {
                                passed = false;

                            }
                        } else if (c == entryProtection::SLPrice) {
                            if (positions.back().SLPrice == order.SLPrice) {
                                passed = false;

                            }
                        } else if (c == entryProtection::AnalizedCandleIndex) {
                            if (positions.back().analizedCandle.index == order.analizedCandle.index) {
                                passed = false;

                            }
                        } else if (c == entryProtection::AnalizedCandeOpenTime) {
                            if (positions.back().analizedCandle.open_time == order.analizedCandle.open_time) {
                                passed = false;

                            }
                        } else if (c == entryProtection::AnalizedCandeCloseTime) {
                            if (positions.back().analizedCandle.close_time == order.analizedCandle.close_time) {
                                passed = false;

                            }
                        } else if (c == entryProtection::EnteredCandleIndex) {
                            if (positions.back().enteredCandle.index == order.enteredCandle.index) {
                                passed = false;

                            }
                        } else if (c == entryProtection::EnteredCandeOpenTime) {
                            if (positions.back().enteredCandle.open_time == order.enteredCandle.open_time) {
                                passed = false;

                            }
                        } else if (c == entryProtection::EnteredCandeCloseTime) {
                            if (positions.back().enteredCandle.close_time == order.enteredCandle.close_time) {
                                passed = false;

                            }
                        }
                    }


                    if (!passed) {
                        writeLogFile({"WARNING", "ORDER addPosition", "positions are empty or Previous and Current positions are the same"});
                        return false;
                    }
                }
            }

            if (entryProtectionRules.pastEntryProtection != 0) {
                if ((chartData.size() - 1) - entryProtectionRules.pastEntryProtection > order.analizedCandle.index) {
                    return false;
                }
            }
        }


        positions.push_back(order);
        return true;
    }

    bool checkEntrys(const std::vector<Candle>& chartData, std::vector<entry>& positions) {
        if (chartData.empty() || positions.empty()) {
            writeLogFile({"WARNING", "ORDER checkEntrys", "chartData or positions is empty"});
            return false;
        }


        bool closedEntry = false;
        for (auto& c : positions) {
            if (c.status == entry::result::Open) {
                for (size_t i = c.enteredCandle.index; i < chartData.size(); i++) {
                    bool isTP = ((c.type == entry::direction::Long) ? chartData[i].high >= c.TPPrice : chartData[i].low <= c.TPPrice);
                    bool isSL = ((c.type == entry::direction::Long) ? chartData[i].low <= c.SLPrice : chartData[i].high >= c.SLPrice);
                    
                    if (isTP && isSL) {
                        c.status =  entry::result::Exitfail;
                        closedEntry = true;

                    } else if (isTP) {
                        c.status = entry::result::TP;
                        closedEntry = true;

                    } else if (isSL) {
                        c.status = entry::result::SL;
                        closedEntry = true;

                    } else {
                        continue;

                    }


                    break;
                }
            }
        }


        return closedEntry;
    }


    std::string returnStatus(const std::vector<entry>& positions, const std::string& exchange, const std::string& timeframe, const double& balance, const int& checkCount, const int& networkErrorCount, const int returnEntryInfo = 0, const bool returnStatistics = true) {
        // Input Check
        if (exchange.empty() || timeframe.empty()) {
            return "";
        }

        
        std::string statusData;
        double newBalance = balance;
        float totalRR = 0.0f;
        size_t totalOPEN = 0;
        size_t totalTP = 0;
        size_t totalSL = 0;
        size_t totalFail = 0;


        statusData = "\n\n";
        statusData += "Status\n";
        statusData += "========================\n";
        statusData += "Exchange: " + exchange + '\n';
        statusData += "Timeframe: " + timeframe + "\n";
        statusData += "Number of Positions: " + std::to_string(positions.size()) + '\n';
        statusData += '\n';

        if (returnEntryInfo > -1) {
            statusData += "<entry-Index>) <profit> <openTime> <type>  <status> <signal-reason> <quantity> <entryPrice> <tpPrice> <slPrice>  <riskReward> <riskPercentage>\n";
            for (size_t i = 0; i < positions.size(); i++) {
                const auto& c = positions[i];

                if (returnEntryInfo != 0 && returnEntryInfo <= i) {
                    break;

                }


                statusData += std::to_string(c.index) + ") ";
                statusData += std::to_string(c.enteredCandle.open_time) + " ";
                switch (c.type) {
                    case entry::Long: statusData += "Long"; break;
                    case entry::Short: statusData += "Short"; break;

                }
                statusData += "  ";
                switch (c.status) {
                    case entry::result::Open: statusData += "Open"; break;
                    case entry::result::Close: statusData += "Close"; break;
                    case entry::result::TP: statusData += "TP"; break;
                    case entry::result::SL: statusData += "SL"; break;
                    case entry::result::Fail: statusData += "Fail"; break;
                    case entry::result::Exitfail: statusData += "ExitFail"; break;

                }
                statusData += " ";
                statusData += c.signalReason + " " + std::to_string(c.quantity) + " " + std::to_string(c.entryPrice) + " " + std::to_string(c.TPPrice) + " " + std::to_string(c.SLPrice) + "  " + std::to_string(c.riskReward) + " " + std::to_string(c.riskPercentage) + "\n";
                statusData += '\n';
            }
        }

        if (returnStatistics) {
            double statisticBalance = balance;

            double totalQuantity = 0.0;
            double totalProfit = 0.0;
            double totalLoss = 0.0;

            // One-Time Values
            double maxQuantity = 0.0;
            double maxProfit = 0.0;
            double maxLoss = 0.0;
            double minQuantity = 0.0;
            double minProfit = 0.0;
            double minLoss = 0.0;

            double averageQuantity = 0.0;
            double averageProfit = 0.0;
            double averageLoss = 0.0;
            double averageRiskReward = 0.0;
            double averageRiskPercentage = 0.0;

            float maximumProfit = 0.0f;
            double maximumProfitPrice = statisticBalance;
            float maximumDrawdown = 0.0f;
            double maximumDrawdownPrice = statisticBalance;

            for (const auto& c : positions) {
                maxQuantity = minQuantity = c.quantity;

                if (c.status == entry::result::TP || c.status == entry::result::SL) {
                    maxProfit = minProfit = (statisticBalance * c.riskReward) / 100.0;
                    maxLoss = minLoss = -(statisticBalance * c.riskPercentage) / 100.0;
                    break;
                }
            }


            double tempTotalRiskReward = 0;
            double tempTotalRiskPercentage = 0;
            for (const auto& c : positions) {
                double profit = (statisticBalance * c.riskReward) / 100.0;
                double loss = -(statisticBalance * c.riskPercentage) / 100.0;


                // Total Values
                totalQuantity += c.quantity;
                if (c.status == entry::result::TP) {
                    statisticBalance += profit;
                    totalProfit += profit;
                    
                } else if (c.status == entry::result::SL) {
                    statisticBalance += loss;
                    totalLoss += loss;

                }


                // "max" Values
                if (c.quantity > maxQuantity) {
                    maxQuantity = c.quantity;

                }

                if (profit > maxProfit) {
                    maxProfit = profit;

                } else if (loss < maxLoss) {
                    maxLoss = loss;

                }

                // "min" Values
                if (minQuantity > c.quantity) {
                    minQuantity = c.quantity;

                }

                if (minProfit > profit) {
                    minProfit = profit;

                } else if (minLoss < loss) {
                    minLoss = loss;

                }


                // "maximum" Values
                if (statisticBalance > maximumProfitPrice) {
                    maximumProfitPrice = statisticBalance;
                    maximumProfit = ((maximumProfitPrice * 100.0f) / balance) - 100.0f;

                } else if (maximumDrawdownPrice > statisticBalance) {
                    maximumDrawdownPrice = statisticBalance;
                    maximumDrawdown = ((maximumDrawdownPrice * 100.0f) / balance) - 100.0f;

                }


                // Temp
                tempTotalRiskReward += c.riskReward;
                tempTotalRiskPercentage += c.riskPercentage;
            }

            if (positions.size() != 0) {
                averageQuantity = totalQuantity / positions.size();
                averageProfit = totalProfit / positions.size();
                averageLoss = totalLoss / positions.size();
                averageRiskReward = tempTotalRiskReward / positions.size();
                averageRiskPercentage = tempTotalRiskPercentage / positions.size();
            }


            statusData += "Statistics\n";
            statusData += "------------------------\n";
            statusData += "Total Quantity: " + std::to_string(totalQuantity) + '\n';
            statusData += "Total Profit: " + std::to_string(totalProfit) + '\n';
            statusData += "Total Loss: " + std::to_string(totalLoss) + '\n';
            statusData += '\n';
            statusData += "One-Time Max Quantity: " + std::to_string(maxQuantity) + '\n';
            statusData += "One-Time Max Profit: " + std::to_string(maxProfit) + '\n';
            statusData += "One-Time Max Loss: " + std::to_string(maxLoss) + '\n';
            statusData += "One-Time Min Quantity: " + std::to_string(minQuantity) + '\n';
            statusData += "One-Time Min Profit: " + std::to_string(minProfit) + '\n';
            statusData += "One-Time Min Loss: " + std::to_string(minLoss) + '\n';
            statusData += '\n';
            statusData += "Average Quantity: " + std::to_string(averageQuantity) + '\n';
            statusData += "Average Profit: " + std::to_string(averageProfit) + '\n';
            statusData += "Average Loss: " + std::to_string(averageLoss) + '\n';
            statusData += "Average Risk Reward: " + std::to_string(averageRiskReward) + '\n';
            statusData += "Average Risk Percentage: " + std::to_string(averageRiskPercentage) + '\n';
            statusData += '\n';
            statusData += "Maximum Profit: %" + std::to_string(maximumProfit) + '\n';
            statusData += "Maximum Profit Price: " + std::to_string(maximumProfitPrice) + '\n';
            statusData += "Maximum Drawdown: %" + std::to_string(maximumDrawdown) + '\n';
            statusData += "Maximum Drawdown Price: " + std::to_string(maximumDrawdownPrice) + '\n';
            statusData += '\n';
        }


        for (const auto& c : positions) {
            double profit = (newBalance * c.riskReward) / 100;
            double loss = (newBalance * c.riskPercentage) / 100;


            if (c.status == entry::result::Open) {
                totalOPEN++;

            } else if (c.status == entry::result::TP) {
                newBalance += profit;
                totalRR += c.riskReward;
                totalTP++;
                
            } else if (c.status == entry::result::SL) {
                newBalance -= loss;
                totalRR -= c.riskPercentage;
                totalSL++;

            } else if (c.status == entry::result::Fail || c.status == entry::result::Exitfail) {
                totalFail++;
            }
        }

        statusData += "Total\n";
        statusData += "------------------------\n";
        statusData += "New Balance: " + std::to_string(newBalance) + '\n';
        statusData += "Before Balance: " + std::to_string(balance) + '\n';
        statusData += "Total Entry: " + std::to_string(positions.size()) + '\n';
        statusData += "Total RR: " + std::to_string(totalRR) + '\n';
        statusData += "OPEN: " + std::to_string(totalOPEN) + '\n';
        statusData += "TP: " + std::to_string(totalTP) + '\n';
        statusData += "SL: " + std::to_string(totalSL) + '\n';
        statusData += "Order Fail: " + std::to_string(totalFail) + '\n';
        statusData += "Winrate: %" + std::to_string((static_cast<float>(totalTP) * 100.0f) / positions.size()) + '\n';
        statusData += '\n';
        statusData += "Check Count: " + std::to_string(checkCount) + '\n';
        statusData += "Network Error Count: " + std::to_string(networkErrorCount) + '\n';
        statusData += '\n';


        return statusData;
    }
}