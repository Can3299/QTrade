#pragma once
#include <cstddef>
#include <cstdint>
#include <openssl/ct.h>
#include <vector>
#include <string>
#include <cmath>
#include <cstdlib>

#define EXTRA_USE_TIME

#include "extra.hpp"
#include "variable.h"
#include "ExtraLog.hpp"


extern ExtraLog OrderLog;


namespace order {
    struct Entry {
        enum Direction {Long, Short};
        enum OrderType {Market, Limit, StopMarket, StopLimit, TrailingStop, OCO, AlgoOrder};
        enum Result {Wait, Open, TP, SL, Close, Fail, ExitFail};


        size_t index = 0;
        //string openOrderID = "OR_" + index;  // Virtual
        //string tpOrderID = "TP_" + index;  // Virtual
        //string slOrderID = "SL_" + index;  // Virtual
        std::string exchange;
        Direction direction;
        OrderType orderType;
        Result status;

        double quantity;
        double entryPrice;
        double TPPrice;
        double SLPrice;
        float riskReward = 2.0f;
        float riskPercentage = 1.0f;
        double profitLoss = 0.0;

        int64_t openTimestamp = 0;
        int64_t closeTimestamp = 0;

        Candle enteredCandle;
        Candle analizedCandle;
        std::string signalReason = "";  // Reason for Entry

        std::string entryNotes = "";


        bool operator<(const Entry& other) const{
            return index < other.index;
        }
    };

    struct EntryProtection {
        enum SameEntryCheckType {Exchange, Direction, OrderType, Status, EntryPrice, TPPrice, SLPrice, RiskReward, RiskPercentage, EnteredCandle_Index, EnteredCande_OpenTime, EnteredCande_CloseTime, AnalizedCandle_Index, AnalizedCande_OpenTime, AnalizedCande_CloseTime, SignalReason};
        enum RiskCalculation {Balance, Margin};


        RiskCalculation riskCalculationUnit = RiskCalculation::Balance;
        double balance = 0.0;
        double margin = 0.0;
        double quantityStepSize = 0.0;  // Step size to be able to open a transaction
        bool insufficientFullMargin = false;  // If the margin is insufficient, the transaction will be opened with full margin.


        bool useProtectionRules = true;
        bool checkInputs = true;
        bool checkOrder = true;
        std::vector<Entry::Direction> entrySuitableDirections = {Entry::Direction::Long, Entry::Direction::Short};
        std::vector<SameEntryCheckType> sameEntry = {EnteredCande_OpenTime, EnteredCande_CloseTime};
        size_t pastEntryProtection = 4;  // Candle / Prevents it from taking a previously established entry./ Use 0 for disable
        size_t stopSeries = 10;  // Stops, stop after stop(Default 10, Use 0 to Close)
    };


    bool addPosition(const std::vector<Candle>& chartData, std::vector<Entry>& positions, const Entry& orderInformation, const EntryProtection& entryProtectionRules) {  // Success or Fail
        // Input Check
        if (chartData.empty()) {
            OrderLog.write({"WARNING", "ORDER addPosition", "chartData ise empty."});
            return false;
        }

        if (orderInformation.analizedCandle.index == 0 || orderInformation.enteredCandle.index == 0) {
            OrderLog.write({"WARNING", "ORDER addPosition", "\"orderInfo.analizedCandleIndex\" was not assigned or was given as \"0\"."});
            return false;
        }


        Entry order = orderInformation;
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
                    if (chartData[i].feature.count((orderInformation.direction == Entry::Direction::Long) ? "SwingLow" : "SwingHigh")) {
                        if (orderInformation.direction == Entry::Direction::Long) {
                            // Swing Low
                            order.SLPrice = chartData[i].low;
                        } else if (orderInformation.direction == Entry::Direction::Short) {
                            // Swing High
                            order.SLPrice = chartData[i].high;
                        }


                        break;
                    }
                }
            }

            // Set Take Profit Price
            if (order.TPPrice == 0.0) {
                if (orderInformation.direction == Entry::Direction::Long) {
                    order.TPPrice = order.entryPrice + ((order.entryPrice - order.SLPrice) * order.riskReward);
                } else if (orderInformation.direction == Entry::Direction::Short) {
                    order.TPPrice = order.entryPrice - ((order.SLPrice - order.entryPrice) * order.riskReward);
                }
            }

            // Set Quantity
            if (order.quantity == 0.0) {
                double riskCalculationUnit;
                if (entryProtectionRules.riskCalculationUnit == EntryProtection::RiskCalculation::Balance) {
                    riskCalculationUnit = entryProtectionRules.balance;

                } else if (entryProtectionRules.riskCalculationUnit == EntryProtection::RiskCalculation::Margin) {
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
            if (orderInformation.direction == Entry::Direction::Long) {
                if (order.TPPrice <= order.entryPrice) {
                    OrderLog.write({"WARNING", "ORDER addPosition", "\"order.TPPrice\" could not set truly"});
                    return false;

                }

                if (order.SLPrice >= order.entryPrice) {
                    OrderLog.write({"WARNING", "ORDER addPosition", "\"order.SLPrice\" could not set truly"});
                    return false;

                }
            } else if (orderInformation.direction == Entry::Direction::Short) {
                if (order.TPPrice >= order.entryPrice) {
                    OrderLog.write({"WARNING", "ORDER addPosition", "\"order.TPPrice\" could not set truly"});
                    return false;

                }

                if (order.SLPrice <= order.entryPrice) {
                    OrderLog.write({"WARNING", "ORDER addPosition", "\"order.SLPrice\" could not set truly"});
                    return false;

                }
            }

            if (order.quantity == 0.0) {
                OrderLog.write({"WARNING", "ORDER addPosition", "\"order.quantity\" could not set truly"});
                return false;
            }
        }


        // Entry Protection Rules
        if (entryProtectionRules.useProtectionRules) {
            if (!entryProtectionRules.entrySuitableDirections.empty()) {
                bool isEntrySuitable = false;
                for (const auto c : entryProtectionRules.entrySuitableDirections) {
                    if (order.direction == c) {
                        isEntrySuitable = true;
                    }
                }

                if (!isEntrySuitable) {
                    OrderLog.write({"WARNING", "ORDER addPosition", "The position does not comply with \"entryProtectionRules.entrySuitableDirections\"."});
                    return false;
                }
            }


            if (!entryProtectionRules.sameEntry.empty() && !positions.empty()) {
                for (const auto& c : entryProtectionRules.sameEntry) {
                    bool passed = true;


                    switch (c) {
                        case EntryProtection::SameEntryCheckType::Exchange:
                            if (positions.back().exchange == order.exchange) {
                                passed = false;
                            }
                            break;
                        
                        case EntryProtection::SameEntryCheckType::Direction:
                            if (positions.back().direction == order.direction) {
                                passed = false;
                            }
                            break;

                        case EntryProtection::SameEntryCheckType::OrderType:
                            if (positions.back().orderType == order.orderType) {
                                passed = false;
                            }
                            break;

                        case EntryProtection::SameEntryCheckType::Status:
                            if (positions.back().status == order.status) {
                                passed = false;
                            }
                            break;

                        case EntryProtection::SameEntryCheckType::EntryPrice: 
                            if (positions.back().entryPrice == order.entryPrice) {
                                passed = false;
                            }
                            break;

                        case EntryProtection::SameEntryCheckType::TPPrice:
                            if (positions.back().TPPrice == order.TPPrice) {
                                passed = false;
                            }
                            break;

                        case EntryProtection::SameEntryCheckType::SLPrice:
                            if (positions.back().SLPrice == order.SLPrice) {
                                passed = false;
                            }
                            break;

                        case EntryProtection::SameEntryCheckType::RiskReward:
                            if (positions.back().riskReward == order.riskReward) {
                                passed = false;
                            }
                            break;

                        case EntryProtection::SameEntryCheckType::RiskPercentage:
                            if (positions.back().riskPercentage == order.riskPercentage) {
                                passed = false;
                            }
                            break;

                        case EntryProtection::SameEntryCheckType::EnteredCandle_Index:
                            if (positions.back().enteredCandle.index == order.enteredCandle.index) {
                                passed = false;
                            }
                            break;

                        case EntryProtection::SameEntryCheckType::EnteredCande_OpenTime:
                            if (positions.back().enteredCandle.open_time == order.enteredCandle.open_time) {
                                passed = false;
                            }
                            break;

                        case EntryProtection::SameEntryCheckType::EnteredCande_CloseTime:
                            if (positions.back().enteredCandle.close_time == order.enteredCandle.close_time) {
                                passed = false;
                            }
                            break;

                        case EntryProtection::SameEntryCheckType::AnalizedCandle_Index:
                            if (positions.back().analizedCandle.index == order.analizedCandle.index) {
                                passed = false;
                            }
                            break;

                        case EntryProtection::SameEntryCheckType::AnalizedCande_OpenTime:
                            if (positions.back().analizedCandle.open_time == order.analizedCandle.open_time) {
                                passed = false;
                            }
                            break;

                        case EntryProtection::SameEntryCheckType::AnalizedCande_CloseTime:
                            if (positions.back().analizedCandle.close_time == order.analizedCandle.close_time) {
                                passed = false;
                            }
                            break;

                        case EntryProtection::SameEntryCheckType::SignalReason:
                            if (positions.back().signalReason == order.signalReason) {
                                passed = false;

                            }
                            break;
                    }

                    if (!passed) {
                        OrderLog.write({"WARNING", "ORDER addPosition", "positions are empty or Previous and Current positions are the same"});
                        return false;
                    }
                }
            }


            if (entryProtectionRules.pastEntryProtection != 0) {
                if ((chartData.size() - 1) - entryProtectionRules.pastEntryProtection > order.analizedCandle.index) {
                    return false;
                }
            }


            if (entryProtectionRules.stopSeries != 0 && positions.size() > entryProtectionRules.stopSeries) {

            }
        }


        positions.push_back(order);
        return true;
    }

    bool checkEntrys(const std::vector<Candle>& chartData, std::vector<Entry>& positions) {
        if (chartData.empty() || positions.empty()) {
            OrderLog.write({"WARNING", "ORDER checkEntrys", "chartData or positions is empty"});
            return false;
        }


        bool closedEntry = false;
        for (auto& c : positions) {
            if (c.status == Entry::Result::Open) {
                for (size_t i = c.enteredCandle.index; i < chartData.size(); i++) {
                    const auto& x = chartData[i];


                    c.profitLoss = ((c.direction == Entry::Direction::Long) ? (x.close - c.entryPrice) * c.quantity : (c.entryPrice - x.close) * c.quantity);


                    bool isTP = ((c.direction == Entry::Direction::Long) ? x.high >= c.TPPrice : x.low <= c.TPPrice);
                    bool isSL = ((c.direction == Entry::Direction::Long) ? x.low <= c.SLPrice : x.high >= c.SLPrice);
                    
                    if (isTP && isSL) {
                        c.status =  Entry::Result::ExitFail;
                        c.closeTimestamp = x.close_time;
                        closedEntry = true;

                    } else if (isTP) {
                        c.status = Entry::Result::TP;
                        c.closeTimestamp = x.close_time;
                        c.profitLoss = ((c.direction == Entry::Direction::Long) ? (c.TPPrice - c.entryPrice) * c.quantity : (c.entryPrice - c.TPPrice) * c.quantity);
                        closedEntry = true;

                    } else if (isSL) {
                        c.status = Entry::Result::SL;
                        c.closeTimestamp = x.close_time;
                        c.profitLoss = ((c.direction == Entry::Direction::Long) ? (c.SLPrice - c.entryPrice) * c.quantity : (c.entryPrice - c.SLPrice) * c.quantity);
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


    std::string returnStatus(const std::vector<Entry>& positions, const std::string& exchange, const std::string& timeframe, const double& balance, const int& checkCount, const int& networkErrorCount, const int returnEntryInfo = 0, const bool returnStatistics = true) {
        // Input Check
        if (exchange.empty() || timeframe.empty()) {
            return "";
        }

        
        std::string statusData;
        double newBalance = balance;
        float totalRR = 0.0f;
        size_t totalWAIT = 0;
        size_t totalOPEN = 0;
        size_t totalTP = 0;
        size_t totalSL = 0;
        size_t totalCLOSE = 0;
        size_t totalFail = 0;


        statusData = "\n\n";
        statusData += "Status\n";
        statusData += "========================\n";
        statusData += "Exchange: " + exchange + '\n';
        statusData += "Timeframe: " + timeframe + "\n";
        statusData += "Number of Positions: " + std::to_string(positions.size()) + '\n';
        statusData += '\n';

        if (returnEntryInfo > -1) {
            statusData += "<entry-Index>) <profit>  <openTime> <closeTime>  <exchange> <type>  <status> <signalReason> <quantity> <entryPrice> <tpPrice> <slPrice>  <riskReward> <riskPercentage>\n";
            for (size_t i = 0; i < positions.size(); i++) {
                const auto& c = positions[i];

                if (returnEntryInfo != 0 && returnEntryInfo <= i) {
                    break;

                }


                statusData += std::to_string(c.index) + ") ";
                statusData += std::to_string(c.profitLoss) + "  ";
                statusData += std::to_string(c.openTimestamp) + " ";
                statusData += std::to_string(c.closeTimestamp) + "  ";
                statusData += positions[i].exchange + " ";
                switch (c.direction) {
                    case Entry::Long: statusData += "Long"; break;
                    case Entry::Short: statusData += "Short"; break;

                }
                statusData += "  ";
                switch (c.status) {
                    case Entry::Result::Wait: statusData += "Wait"; break;
                    case Entry::Result::Close: statusData += "Close"; break;
                    case Entry::Result::TP: statusData += "TP"; break;
                    case Entry::Result::SL: statusData += "SL"; break;
                    case Entry::Result::Open: statusData += "Open"; break;
                    case Entry::Result::Fail: statusData += "Fail"; break;
                    case Entry::Result::ExitFail: statusData += "ExitFail"; break;

                }
                statusData += " ";
                statusData += c.signalReason + " " + std::to_string(c.quantity) + " " + std::to_string(c.entryPrice) + " " + std::to_string(c.TPPrice) + " " + std::to_string(c.SLPrice) + "  " + std::to_string(c.riskReward) + " " + std::to_string(c.riskPercentage) + "\n";
                statusData += '\n';
            }
        }

        if (returnStatistics) {
            double statisticBalance = balance;

            // Total Values
            double totalQuantity = 0.0;
            double totalProfit = 0.0;
            double totalLoss = 0.0;

            // One-Time max/min Values
            double maxQuantity = 0.0;
            double minQuantity = 0.0;
            double maxProfit = 0.0;
            double minProfit = 0.0;
            double maxLoss = 0.0;
            double minLoss = 0.0;

            // Average Values
            std::string averageEntryOpenTime = "";
            std::string averageTimeBetweenEntrys = "";
            double averageQuantity = 0.0;
            double averageProfit = 0.0;
            double averageLoss = 0.0;
            double averageRiskReward = 0.0;
            double averageRiskPercentage = 0.0;

            // Maximum Values
            float maximumProfit = 0.0f;
            double maximumProfitPrice = statisticBalance;
            float maximumDrawdown = 0.0f;
            double maximumDrawdownPrice = statisticBalance;

            // Assign the first data for "One-Time max/min Values"
            for (const auto& c : positions) {
                maxQuantity = minQuantity = c.quantity;

                if (c.status == Entry::Result::TP || c.status == Entry::Result::SL) {
                    maxProfit = minProfit = (statisticBalance * c.riskReward) / 100.0;
                    maxLoss = minLoss = -(statisticBalance * c.riskPercentage) / 100.0;
                    break;
                }
            }


            int64_t tempTotalEntryOpenTime = 0.0L;
            double tempTotalRiskReward = 0.0;
            double tempTotalRiskPercentage = 0.0;
            for (const auto& c : positions) {
                // Total Values
                totalQuantity += c.quantity;
                if (c.profitLoss > 0) {
                    totalProfit += c.profitLoss;
                } else if (c.profitLoss < 0) {
                    totalLoss += c.profitLoss;
                }


                // One-Time max/min Values
                if (c.quantity > maxQuantity) {
                    maxQuantity = c.quantity;

                } else if (minQuantity > c.quantity) {
                    minQuantity = c.quantity;

                }

                if (c.profitLoss > maxProfit) {
                    maxProfit = c.profitLoss;

                } else if (c.profitLoss < maxLoss) {
                    maxLoss = c.profitLoss;

                }


                if (minProfit > c.profitLoss) {
                    minProfit = c.profitLoss;

                } else if (minLoss < c.profitLoss) {
                    minLoss = c.profitLoss;

                }


                // Average Values Temp
                tempTotalEntryOpenTime += ((c.closeTimestamp != 0) ? c.closeTimestamp - c.openTimestamp : 0);
                tempTotalRiskReward += c.riskReward;
                tempTotalRiskPercentage += c.riskPercentage;

                // Maximum Values
                if (statisticBalance > maximumProfitPrice) {
                    maximumProfitPrice = statisticBalance;
                    maximumProfit = ((maximumProfitPrice * 100.0f) / balance) - 100.0f;

                } else if (maximumDrawdownPrice > statisticBalance) {
                    maximumDrawdownPrice = statisticBalance;
                    maximumDrawdown = ((maximumDrawdownPrice * 100.0f) / balance) - 100.0f;

                }
            }

            // Average Values
            if (positions.size() > 0) {
                int64_t tempTotalTimeBetweenEntrys = 0;
                int tempValidDifferences = 0;
                if (positions.size() > 1) {
                    for (size_t i = 1; i < positions.size(); i++) {
                        const auto& prev = positions[i - 1];
                        const auto& curr = positions[i];

                        if (prev.closeTimestamp != 0 && curr.closeTimestamp != 0) {
                            tempTotalTimeBetweenEntrys += curr.closeTimestamp - prev.closeTimestamp;
                            tempValidDifferences++;
                        }
                    }
                }

                averageEntryOpenTime =  secToTime((tempTotalEntryOpenTime / positions.size()) / 1000);  // Millisecond -> Second -> Time
                averageTimeBetweenEntrys = secToTime(((tempTotalTimeBetweenEntrys > 0) ? (tempTotalTimeBetweenEntrys / tempValidDifferences) / 1000 : 0));  // Millisecond -> Second/0 -> Time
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
            statusData += "Average Entry Open Time: " + averageEntryOpenTime + '\n';
            statusData += "Average Time Between Entrys: " + averageTimeBetweenEntrys + '\n';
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
            newBalance += c.profitLoss;

            switch (c.status) {
                case Entry::Result::Wait:
                    totalWAIT++;
                    break;

                case Entry::Result::Open:
                    totalOPEN++;
                    break;
                
                case Entry::Result::TP:
                    totalRR += c.riskReward;
                    totalTP++;
                    break;

                case Entry::Result::SL:
                    totalRR -= c.riskPercentage;
                    totalSL++;
                    break;

                case Entry::Result::Close:
                    totalCLOSE++;
                    break;

                case Entry::Result::Fail:
                    totalFail++;
                    break;
                
                case Entry::Result::ExitFail:
                    totalFail++;
                    break;
            }
        }

        statusData += "Total\n";
        statusData += "------------------------\n";
        statusData += "New Balance: " + std::to_string(newBalance) + '\n';
        statusData += "Before Balance: " + std::to_string(balance) + '\n';
        statusData += "Total Entry: " + std::to_string(positions.size()) + '\n';
        statusData += "Total RR: " + std::to_string(totalRR) + '\n';
        statusData += "WAIT: " + std::to_string(totalWAIT) + '\n';
        statusData += "OPEN: " + std::to_string(totalOPEN) + '\n';
        statusData += "TP: " + std::to_string(totalTP) + '\n';
        statusData += "SL: " + std::to_string(totalSL) + '\n';
        statusData += "EARLY CLOSE: " + std::to_string(totalCLOSE) + '\n';
        statusData += "FAIL: " + std::to_string(totalFail) + '\n';
        statusData += "Winrate: %" + std::to_string((static_cast<float>(totalTP) * 100.0f) / positions.size()) + '\n';
        statusData += '\n';
        statusData += "Check Count: " + std::to_string(checkCount) + '\n';
        statusData += "Network Error Count: " + std::to_string(networkErrorCount) + '\n';
        statusData += '\n';


        return statusData;
    }
}