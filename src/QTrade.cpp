#include <iostream>
#include <fstream>
#include <filesystem>
#include <atomic>
#include <vector>
#include <string>
#include <chrono>
#include <thread>

#include "./include/json.hpp"
#include "./include/variable.h"
#include "./include/log.hpp"
#include "./include/network.hpp"
#include "./include/analyze.hpp"
#include "./include/order/platform/binance.hpp"
#include "./include/analysis/strategies/MACD.hpp"

// -lcurl -lssl -lcrypto -lboost_system -lpthread

namespace fs = std::filesystem;

atomic<bool> startCheck(true);


void showInfoT(vector<position>& positions, const string& symbol, float& balance, float& beforeBalance, float& riskPercentage, float& riskReward, int&checkCount, int networkErrorCount, bool returnEntryInfo) {
    char ch;
    while (true) {
        this_thread::sleep_for(chrono::milliseconds(1000));

        ch = getchar();
        if (ch == '\n') {  // ENTER
            cout << endl << endl;
            cout << returnStatus(positions, symbol, balance, beforeBalance, riskPercentage, riskReward, checkCount, networkErrorCount, returnEntryInfo);
        } else if (ch == '27') {  // ESC
            startCheck = false;
        }

        ch = NULL;
    }
}

int main() {
    vector<Candle> data;
    vector<position> positions;
    sMACD::entryProtection entryProtectionRules;

    string symbol;
    string timeframe;
    int64_t controlTime;
    int candleDataLength;
    string connectionType = "websocket"; // websocket, rest
    string tradeType("demo");  // real, backtest, futuretest, testParameters
    float balance;
    float beforeBalance;
    float riskPercentage(1);
    float riskReward(2);
    size_t lookBack = 10;
    size_t tolerance = 5;
    
    vector<string> APICache;
    APICache.reserve(2);


    // Get Varaible
    {
        string dataPath = "./data/";
        string dataFileName = "./data/data.tbot";
        bool askQuestions;
        vector<string> configPaths;
        json configJsonData;

        // Find Configs
        try {
            for (const auto& entry : fs::recursive_directory_iterator(dataPath)) {
                if (entry.path().filename().string().find(".json") != string::npos) {  // Config FIles
                    configPaths.push_back(entry.path().string());
                }
            }
        } catch(const fs::filesystem_error& e) {
            cerr << "Error: " << e.what() << endl;
        }

        if (configPaths.empty()) {  // Config files not found
            askQuestions = true;
        } else {  // Config files found
            askQuestions = false;
        }


        string answer;
        ifstream configFile;

        if (askQuestions == false) {
            cout << endl;
            cout << "|| Configuration files found! Which one would you like to use?" << endl;
            for (size_t i = 0; i < configPaths.size(); i++) {
                cout << "| " << i << ") " << configPaths[i] << endl;;
            }
            cout << "| -1) Ask Questions" << endl;
            cout << "> ";
            cin >> answer;

            if (configPaths.size() > stoi(answer) && stoi(answer) >= 0) {
                configFile.open(configPaths[stoi(answer)], ios::binary);
                
                if (configFile.is_open()) {
                    configFile >> configJsonData;
                    askQuestions = false;

                    // get TraderType from config file
                    if (configJsonData.contains("type")) {
                        if (configJsonData["type"] == "general") {
                            // Pass
                        } else if (configJsonData["type"] == "real") {
                            tradeType = "real";
                        } else if (configJsonData["type"] == "backtest") {
                            tradeType = "backtest";
                        } else if (configJsonData["type"] == "futuretest") {
                            tradeType = "futuretest";
                        } else if (configJsonData["type"] == "testParameters") {
                            tradeType = "testParameters";
                        } else {
                            // Connot find Type
                        }
                        cout << "| Trade Type setted to: " << tradeType << endl;
                    }

                } else {
                    cerr << "Cannnot open selected Config file." << endl;
                    writeLogFile("Cannnot open selected Config file.", "./data/tradingBot.log");
                    askQuestions = true;
                }
            } else {
                askQuestions = true;
            }
        }

        if (tradeType == "demo") {
            cout << endl;
            cout << "|| Please choose what you want to do:" << endl;
            cout << "| 1) Trade" << endl;
            cout << "| 2) Test" << endl;
            cout << "| 3) Settings" << endl;
            cout << "> ";
            cin >> answer;

            if (answer == "Test" || answer == "test" || answer == "2") {
                cout << endl;
                cout << "|| Please choose what you want to do:" << endl;
                cout << "| 1) BackTest" << endl;
                cout << "| 2) FutureTest" << endl;
                cout << "| 3) Test Parameters" << endl;
                cout << "> ";
                cin >> answer;

                if (answer == "BackTest" || answer == "backtest" || answer == "1") {
                    tradeType = "backtest";
                } else if (answer == "FutureTest" || answer == "futuretest" || answer == "2") {
                    tradeType = "futuretest";
                } else if (answer == "Test Parameters" || answer == "test parameters" || answer == "3") {
                    tradeType = "testParameters";
                } else {
                    exit(0);
                }
            } else if (answer == "Trade" || answer == "trade" || answer == "1") {
                tradeType = "real";
            } else if (answer == "Settings" || answer == "settings" || answer == "3") {
                // Coming Soon
                exit(0);
            } else {
                exit(0);
            }
        }

        if (!askQuestions && configJsonData.contains("symbol")) {
            symbol = configJsonData["symbol"];
            cout << "| Symbol setted to: " << symbol << endl;
        } else {
            cout << endl;
            cout << "|| Please enter the Pair you want to open a Trade(Ex/ BTCUSDC | EURUSD):" << endl;
            cout << "> ";
            cin >> symbol;
        }

        if (!askQuestions && configJsonData.contains("timeframe")) {
            timeframe = configJsonData["timeframe"];
            cout << "| timeFrame setted to: " << timeframe << endl;
        } else {
            cout << endl;
            cout << "|| Please enter the Timeframe you want to open a Trade(Ex/ 3m | 1h | 1M):" << endl;
            cout << "> ";
            cin >> timeframe;
        }
        

        if (tradeType != "backtest") {
            if (!askQuestions && configJsonData.contains("controlTime")) {
                controlTime = timeToSec(configJsonData["controlTime"]);
                cout << "| controlTime setted to: " << controlTime << endl;
            } else {
                cout << endl;
                cout << "|| Please select how long it needs to be checked(Ex/ Same As The Timeframe):" << endl;
                cout << "> ";
                cin >> answer;
                controlTime = timeToSec(answer);
            }
        }

        if (!askQuestions && configJsonData.contains("candleDataLength")) {
            candleDataLength = configJsonData["candleDataLength"];
            cout << "| candleDataLength setted to: " << candleDataLength << endl;
        } else {
            cout << endl;
            cout << "Please specify how much Candle should be extracted from the API at one time(Ex/ 100):" << endl;
            cout << "> ";
            cin >> answer;
            candleDataLength = stoi(answer);
        }

        if ((tradeType != "real" && tradeType != "futuretest") && tradeType == "backtest") {
            if (!askQuestions && configJsonData.contains("demoCandleData")) {
                candleDataLength = configJsonData["demoCandleData"];
                cout << "| demoCandleData setted to: " << candleDataLength << endl;
            } else {
                cout << endl;
                cout << "Please specify how much Candle should be extracted from the API at one time(Ex/ 100):" << endl;
                cout << "> ";
                cin >> answer;
                candleDataLength = stoi(answer);
            }
        }

        if (tradeType != "real" && (tradeType == "backtest" || tradeType == "futuretest")) {
            if (!askQuestions && configJsonData.contains("demoBalance")) {
                balance = configJsonData["demoBalance"];
                cout << "| balance setted to: " << balance << endl;
            } else {
                cout << endl;
                cout << "|| Please select the Demo balance you want to use:" << endl;
                cout << "> ";
                cin >> answer;

                balance = stof(answer);
            }
        }

        if (!askQuestions && configJsonData.contains("riskPercentage")) {
            riskPercentage = configJsonData["riskPercentage"];
            cout << "| riskPercentage setted to: " << riskPercentage << endl;
        } else {
            cout << endl;
            cout << "|| Please enter Percentage of your Balance you are RISKING(Ex/ 1):" << endl;
            cout << "> ";
            cin >> answer;
            riskPercentage = stof(answer);
        }

        if (!askQuestions && configJsonData.contains("riskReward")) {
            riskReward = configJsonData["riskReward"];
            cout << "| riskReward setted to: " << riskReward << endl;
        } else {
            cout << endl;
            cout << "|| Please enter the Risk/Reward(RR) rate(Ex/ 2):" << endl;
            cout << "> ";
            cin >> answer;
            riskReward = stof(answer);
        }

        if (!askQuestions && configJsonData.contains("lookBack")) {
            lookBack = configJsonData["lookBack"];
            cout << "| lookBack setted to: " << lookBack << endl;
        } else {
            cout << endl;
            cout << "|| Enter the amount of Candles to look for when searching for an Entry[lookBack + nowCandle + lookBack](Ex/ 10):" << endl;
            cout << "> ";
            cin >> answer;
            lookBack = stoi(answer);
        }

        if (!askQuestions && configJsonData.contains("tolerance")) {
            tolerance = configJsonData["tolerance"];
            cout << "| tolerance setted to: " << tolerance << endl;
        } else {
            cout << endl;
            cout << "|| Enter how many Candles you want to spend on that Entry before entering the Entry[Entry + tolerance + nowCandle](Ex/ 5):" << endl;
            cout << "> ";
            cin >> answer;
            tolerance = stoi(answer);
        }

        // API
        if (tradeType == "real") {
            if (configJsonData.contains("API_Key")) {
                cout << "| PLEASE BE CAREFUL WITH MEMORY LEAKS AND FILE PERMISSIONS. PRESS enter TO ASSIGN THE \"API_Key\" DATA TO \"const string\".";
                cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');  // Remove Last Enter Key
                cin.get();  // Wait for ENTER

                APICache.push_back(configJsonData["API_Key"]);
            } else {
                cerr << "Cannot get API_Key data" << endl;
                writeLogFile("Cannot get API_Key data", "./data/tradingBot.log");
                exit(1);
            }

            if (configJsonData.contains("API_Secret")) {
                cout << "| PLEASE BE CAREFUL WITH MEMORY LEAKS AND FILE PERMISSIONS. PRESS enter TO ASSIGN THE \"API_Secret\" DATA TO \"const string\"."; // Remove Last Enter Key
                cin.get();  // Wait for ENTER

                APICache.push_back(configJsonData["API_Secret"]);
            } else {
                cerr << "Cannot get API_Key data" << endl;
                writeLogFile("Cannot get API_Key data", "./data/tradingBot.log");
                exit(1);
            }
        }

        entryProtectionRules.quantityStepSize = getQuantityStepSize(symbol);
        cout << "| entryProtectionRules.quantityStepSize setted to: " << entryProtectionRules.quantityStepSize << endl;

        cout << endl;
        cout << "|| Everything is completed, press ENTER(Twice for real) key to Continue" << endl;
        cout << "> ";
        cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');  // Remove Last Enter Key
        cin.get();  // Wait for ENTER
    }

    // API
    const string API_Key = !APICache.empty() ? APICache[0] : "";
    const string API_Secret = !APICache.empty() ? APICache[1] : "";
    if (APICache.empty() && tradeType == "real") {
        tradeType = "futuretest";
    }
    APICache.clear();

    const string apiAddr = "https://api.binance.com/api/v3/klines?symbol=" + symbol + "&interval=" + timeframe + "&limit=" + to_string(candleDataLength);
    cout << "Data API url: " << apiAddr << endl;


    if (tradeType == "backtest") {
        balance = beforeBalance;
        //cout << sMACD::backtest(symbol, timeframe, 30, entryProtectionRules_macd, settings_macd, entryprotection_order);
        exit(0);
    } else if (tradeType == "futuretest") {

    } else if (tradeType == "testParameters") {
        vector<string> dataFiles;
        size_t maxLookBack = 1000;
        size_t maxTolerance = 50;

        // Thread 1 (lookBack)
        {
            for (size_t i = 1; i <= maxLookBack; i++) {
                // Tolerance
                for (size_t x = 1; x <= maxTolerance; x++) {
                    //testStrategyParam(data, symbol, timeframe, candleDataLength, balance, riskPercentage, riskReward, i, x, entryProtectionRules);
                    cout << "Tested lookBack " << i << ", tolerance " << x << "." << endl;
                }
            }
        }

    } else if (tradeType == "real") {
        setFuturesSettings(API_Key, API_Secret, symbol, "ISOLATED", "false", "true", 25);
        balance = getAccountBalance(API_Key, API_Secret, symbol, "FUTURES");
    } else {
        writeLogFile("Please enter an appropriate trader type", "./data/tradingBot.log");
        exit(1);
    }
    beforeBalance = balance;

    // Main Loop
    int checkCount = 0;
    int networkErrorCount = 0;
    bool connectionDoOnce = false;
    vector<position> oldPositions = positions;

    thread t1(showInfoT, ref(positions), ref(symbol), ref(balance), ref(beforeBalance), ref(riskPercentage), ref(riskReward), ref(checkCount), ref(networkErrorCount), true);
    t1.detach();


    while (startCheck) {
        checkCount++;
        cout << "\033[2J\033[H";  // Clear Screen

        if (connectionType == "websocket") {
            if (!connectionDoOnce){
                connectionDoOnce = true;
                string symbolLower = symbol;
                transform(symbolLower.begin(), symbolLower.end(), symbolLower.begin(), ::tolower);

                thread t2(conncetWebsocket, ref(data),"stream.binance.com", "9443", "/ws/" + symbolLower + "@kline_" + timeframe, ref(candleDataLength), ref(apiAddr), ref(networkErrorCount));
                t2.detach();
                continue;
            }

            // Delete to prevent reappointments
            for (auto& c : data) {
                c.feature.clear();
            }
        } else if (!connectionDoOnce) {
            data.clear();
            if (!getData(data, apiAddr)) {
                cout << "Network Error" << endl;
                networkErrorCount++;
                continue;
            }
        }

        analyzeChart(data, lookBack, entryProtectionRules);

        findEntry(data, positions, riskPercentage, riskReward, lookBack, tolerance, balance, entryProtectionRules);

        checkEntrys(data, positions);

        // Real Trade
        if (tradeType == "real") {
            //balance = getAccountBalance(API_Key, API_Secret, symbol, "FUTURES");

            if ((oldPositions.size() != positions.size()) && !positions.empty()) {
                vector<position> newPositions;

                if (!oldPositions.empty()) {
                    set_symmetric_difference(positions.begin(), positions.end(), oldPositions.begin(), oldPositions.end(), back_inserter(newPositions));
                } else {
                    newPositions.push_back(positions.back());
                }

                for (const auto& c : newPositions) {
                    string positionData = c.result + "        " + (c.isOpen == true ? "true" : "false");
                    writeLogFile(positionData, "./data/tradingBot.log");
                    if (c.result == "OPEN" && c.isOpen == false) {
                        bool entryStatus = placeFuturesOrder(API_Key, API_Secret, "OR_" + to_string(c.index), symbol, "MARKET", c.type == "Long" ? "BUY" : "SELL", c.quantity, c.type == "Long" ? "LONG" : "SHORT");
                        if (entryStatus) {
                            binance::setTPOrSL(API_Key, API_Secret, "TP_" + to_string(c.index), symbol, "TAKE_PROFIT_MARKET", c.type == "Long" ? "SELL" : "BUY", c.quantity, c.TPPrice, c.type == "Long" ? "LONG" : "SHORT");
                            binance::setTPOrSL(API_Key, API_Secret, "SL_" + to_string(c.index), symbol, "STOP_MARKET", c.type == "Long" ? "SELL" : "BUY", c.quantity, c.SLPrice, c.type == "Long" ? "LONG" : "SHORT");
                        }
                        writeLogFile("Opening New Entry", "./data/tradingBot.log");

                        // Change Is Open
                        for (auto& p : positions) {
                            if (p.index == c.index) {
                                writeLogFile("Position settet to open", "./data/tradingBot.log");
                                if (!entryStatus) {
                                    p.result = "FAIL";
                                    p.isOpen = false;
                                    writeLogFile("Warning(placeFuturesOrder): Position failed.", "./data/tradingBot.log");
                                }
                                p.isOpen = true;
                                writeLogFile("Opening new Entry", "./data/tradingBot.log");
                            }
                        }
                    }
                }

                oldPositions = positions;
            }

            for (auto& p : positions) {
                if (p.result != "OPEN") {
                    cout << "Void" << endl;
                }

                if ((p.result == "TP" || p.result == "SL") && p.isOpen == true) {
                    writeLogFile("Cancelling Order", "./data/tradingBot.log");
                    cancelOrder(API_Key, API_Secret, "TP_" + to_string(p.index), symbol);
                    cancelOrder(API_Key, API_Secret, "SL_" + to_string(p.index), symbol);

                    // Change Is Open
                    p.isOpen = false;
                }
            }
        }

        // Print
        for (const auto& c : data) {
            cout << c.index << "   "
                << "Feature: " << c.feature << "   "
                << "Open: " << c.open << "   "
                << "High: " << c.high << "   "
                << "Low: " << c.low << "   "
                << "Close: " << c.close << endl;
        }

        if (entryProtectionRules.counterTrend && !entryProtectionRules.counterTrendEntry.empty()) {
            cout << endl;
            cout << "Current Trend: "  << entryProtectionRules.counterTrendEntry << endl;
        }

        cout << endl;
        for (const auto& c : positions) {
            if (c.result == "OPEN") {
                cout << c.index << " "
                << c.analizedCandleIndex << " "
                << c.enteredCandleIndex << ")" << "   "
                << "Result: " << c.result << "   " 
                << "Type  : " << c.type << "   " 
                << "EntryP: " << c.entryPrice << "   " 
                << "SLPric: " << c.SLPrice << "   " 
                << "TPPric: " << c.TPPrice << "   " 
                << "SLRisk: " << c.SLRisk << "   "
                << "Quanti: " << c.quantity << "   "
                << "Signal: " << c.signalType << endl;
            }
        }

        this_thread::sleep_for(chrono::seconds(controlTime));
    }
    return 0;
}