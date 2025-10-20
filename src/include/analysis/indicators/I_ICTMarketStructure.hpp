#pragma once
#include <iostream>
#include <vector>

#include "variable.h"

void analyzeWithMarketStructure(std::vector<Candle>& chartData, const size_t& lookBack) {  // Success true/false
    // Intermediate Term High(ITH)/Intermediate Term Low(ITL)
    {
        if (!chartData.empty()) {
            size_t ITXLookBack = lookBack;
            if (chartData.size() < ITXLookBack * 2 + 1) {
                std::cerr << "Not Enough Chart Data" << std::endl;
                return;
            }

            // Intermediate Term High(ITH)
            for (size_t i = 0; i < chartData.size() - 1; i++) {
                if (chartData[i].feature.find("SwingHigh") == std::string::npos) {
                    continue;  // Look Only Swing Highs
                }

                bool findedITXLeft = false;
                bool findedITXRight = false;

                if (i < ITXLookBack) {
                    continue;
                } else if ((i + ITXLookBack) >= chartData.size())  {
                    bool continueLoop = false;
                    for (size_t x = i + 1; x < chartData.size(); x++) {
                        if (chartData[x].feature.find("SwingHigh") != std::string::npos) {
                            continueLoop = true;
                            break;
                        }
                    }
                    if (!continueLoop) {
                        continue;
                    }
                }

                // Left Swing High
                for (size_t x = i - ITXLookBack; x < i; x++) {
                    if (chartData[x].feature.find("SwingHigh") != std::string::npos && chartData[i].high > chartData[x].high) {
                        findedITXLeft = true;
                        break;
                    }
                }

                // Right Swing High
                for (size_t y = i + 1; y <= i + ITXLookBack && y < chartData.size(); y++) {
                    if (chartData[y].feature.find("SwingHigh") != std::string::npos && chartData[i].high > chartData[y].high) {
                        findedITXRight = true;
                        break;
                    }
                }


                if (findedITXLeft && findedITXRight) {
                    chartData[i].feature += "ITH ";
                }
            }

            // Intermediate Term Low(ITL)
            for (size_t i = 0; i < chartData.size() - 1; i++) {
                if (chartData[i].feature.find("SwingLow") == std::string::npos) {
                    continue;  // Look Only Swing Lows
                }

                bool findedITXLeft = false;
                bool findedITXRight = false;

                if (i < ITXLookBack) {
                    continue;
                } else if ((i + ITXLookBack) >= chartData.size())  {
                    bool continueLoop = false;
                    for (size_t x = i + 1; x < chartData.size(); x++) {
                        if (chartData[x].feature.find("SwingLow") != std::string::npos) {
                            continueLoop = true;
                            break;
                        }
                    }
                    if (!continueLoop) {
                        continue;
                    }
                }

                // Left Swing Low
                for (size_t x = i - ITXLookBack; x < i; x++) {
                    if (chartData[x].feature.find("SwingLow") != std::string::npos && chartData[i].low < chartData[x].low) {
                        findedITXLeft = true;
                        break;
                    }
                }

                // Right Swing Low
                for (size_t y = i + 1; y <= i + ITXLookBack && y < chartData.size(); y++) {
                    if (chartData[y].feature.find("SwingLow") != std::string::npos && chartData[i].low < chartData[y].low) {
                        findedITXRight = true;
                        break;
                    }
                }


                if (findedITXLeft && findedITXRight) {
                    chartData[i].feature += "ITL ";
                }
            }
        }

    }
    // Long Term High(LTH)/Long Term Low(LTL)
    {
        if (!chartData.empty()) {
            size_t LTXLookBack = lookBack * 3;
            if (chartData.size() < LTXLookBack * 2 + 1) {
                std::cerr << "Not Enough Chart Data" << std::endl;
                return;
            }

            // Long Term High(LTH)
            for (size_t i = 0; i < chartData.size() - 1; i++) {
                if (chartData[i].feature.find("ITH") == std::string::npos) {
                    continue;  // Look Only ITH
                }

                bool findedITXLeft = false;
                bool findedITXRight = false;

                if (i < LTXLookBack) {
                    continue;
                } else if ((i + LTXLookBack) >= chartData.size())  {
                    bool continueLoop = false;
                    for (size_t x = i + 1; x < chartData.size(); x++) {
                        if (chartData[x].feature.find("ITH") != std::string::npos) {
                            continueLoop = true;
                            break;
                        }
                    }
                    if (!continueLoop) {
                        continue;
                    }
                }

                // Left ITH
                for (size_t x = i - LTXLookBack; x < i; x++) {
                    if (chartData[x].feature.find("ITH") != std::string::npos && chartData[i].high > chartData[x].high) {
                        findedITXLeft = true;
                        break;
                    }
                }

                // Right ITH
                for (size_t y = i + 1; y <= i + LTXLookBack && y < chartData.size(); y++) {
                    if (chartData[y].feature.find("ITH") != std::string::npos && chartData[i].high > chartData[y].high) {
                        findedITXRight = true;
                        break;
                    }
                }


                if (findedITXLeft && findedITXRight) {
                    chartData[i].feature += "LTH ";
                }
            }

            // Long Term Low(LTL)
            for (size_t i = 0; i < chartData.size() - 1; i++) {
                if (chartData[i].feature.find("ITL") == std::string::npos) {
                    continue;  // Look Only ITL
                }

                bool findedITXLeft = false;
                bool findedITXRight = false;

                if (i < LTXLookBack) {
                    continue;
                } else if ((i + LTXLookBack) >= chartData.size())  {
                    bool continueLoop = false;
                    for (size_t x = i + 1; x < chartData.size(); x++) {
                        if (chartData[x].feature.find("ITL") != std::string::npos) {
                            continueLoop = true;
                            break;
                        }
                    }
                    if (!continueLoop) {
                        continue;
                    }
                }

                // Left ITL
                for (size_t x = i - LTXLookBack; x < i; x++) {
                    if (chartData[x].feature.find("ITL") != std::string::npos && chartData[i].low < chartData[x].low) {
                        findedITXLeft = true;
                        break;
                    }
                }

                // Right ITL
                for (size_t y = i + 1; y <= i + LTXLookBack && y < chartData.size(); y++) {
                    if (chartData[y].feature.find("ITL") != std::string::npos && chartData[i].low < chartData[y].low) {
                        findedITXRight = true;
                        break;
                    }
                }


                if (findedITXLeft && findedITXRight) {
                    chartData[i].feature += "LTL ";
                }
            }
        }
    }
}