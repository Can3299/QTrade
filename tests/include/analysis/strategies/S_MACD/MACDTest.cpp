#include <iostream>

#define USE_TESTING

#include "ExtraLog.hpp"
#include "order/order.hpp"
#include "analysis/strategies/S_MACD/MACD.hpp"
#include "order/platform/Binance/binance.hpp"

using namespace std;


string GlobalLogFile = "./data/QTrade.log";


int main() {
    writeLogFile({"INFO", "main", "Program started"});
    string answer;


    cout << "|| Plese Select what you want to do:" << endl;
    cout << "| 0) Real(Binance)" << endl;
    cout << "| 1) Featuretest" << endl;
    cout << "| 2) Backtest" << endl;
    cout << "> ";
    cin >> answer;

    vector<Candle> chartData;
    vector<order::entry> positions;
    string exchange = "BTC/USDC";
    string timeframe = "1m";
    string backtestTime = "1D";
    string getMethod = "get";
    double startBalance = 100.0;

    string baseCurrency = exchange.substr(0, exchange.find("/"));  // Return character before "/" in "exchange"
    string quoteCurrency = exchange.substr(exchange.find("/") + 1);  // Return character after "/" in "exchange"
    
    order::entry defaultOrderSettings;
    settings_SuperTrend settings_supertrend;
    settings_EMA settings_ema;
    settings_MACD settings_macd;
    sMACD::entryProtection entryProtectionRules_smacd;
    order::entryProtection entryProtectionRules_order;

    const string apiAddr = "https://api.binance.com/api/v3/klines?symbol=" + baseCurrency + quoteCurrency + "&interval=" + timeframe + "&limit=" + "1000";

    // Settings
    defaultOrderSettings.quantity = 0.0;
    defaultOrderSettings.TPPrice = 0.0;
    defaultOrderSettings.SLPrice = 0.0;
    defaultOrderSettings.riskReward = 2.0f;
    defaultOrderSettings.riskPercentage = 1.0f;

    settings_supertrend.factor = 3.0;

    settings_ema.period = 9;

    settings_macd.fastLength = 12;
    settings_macd.slowLength = 26;
    settings_macd.signalSmooth = 9;

    entryProtectionRules_smacd.useProtectionRules = true;
    entryProtectionRules_smacd.checkCandle = sMACD::entryProtection::CurrentCandle;
    entryProtectionRules_smacd.sideProtection = true;
    entryProtectionRules_smacd.trendProtection = true;
    entryProtectionRules_smacd.zeroLineTolerance = 20.0;

    entryProtectionRules_order.useProtectionRules = true;
    entryProtectionRules_order.balance = startBalance;
    entryProtectionRules_order.quantityStepSize = 0.0;
    entryProtectionRules_order.checkInputs = true;
    entryProtectionRules_order.checkOrder = true;
    entryProtectionRules_order.sameEntry = {order::entryProtection::AnalizedCandeOpenTime};  // order::entryProtection::AnalizedCandeCloseTime
    entryProtectionRules_order.pastEntryProtection = 4;
    entryProtectionRules_order.stopSeries = 10;


    cout << endl << endl;
    cout << "|| Parameters Setted To:" << endl;
    cout << "| Exchange: " << exchange << endl;
    cout << "| Timeframe: " << timeframe << endl;
    cout << "| Backtest Time: " << backtestTime << endl;
    cout << "| Get Method: " << getMethod << endl;
    cout << endl;
    cout << "| Order Settings quantity: " << defaultOrderSettings.quantity << endl;
    cout << "| Order Settings TPPrice: " << defaultOrderSettings.TPPrice << endl;
    cout << "| Order Settings SLPrice: " << defaultOrderSettings.SLPrice << endl;
    cout << "| Order Settings riskReward: " << defaultOrderSettings.riskReward << endl;
    cout << "| Order Settings riskPercentage: " << defaultOrderSettings.riskPercentage << endl;
    cout << endl;
    cout << "| SuperTrend Settings factor: " << settings_supertrend.factor << endl;
    cout << endl;
    cout << "| EMA Settings period: " << settings_ema.period << endl;
    cout << endl;
    cout << "| MACD Settings fastLength: " << settings_macd.fastLength << endl;
    cout << "| MACD Settings signalSmooth: " << settings_macd.signalSmooth << endl;
    cout << "| MACD Settings slowLength: " << settings_macd.slowLength << endl;
    cout << endl;
    cout << "| EPR sMACD useProtectionRules: " << entryProtectionRules_smacd.useProtectionRules << endl;
    cout << "| EPR sMACD checkCandle: " << entryProtectionRules_smacd.checkCandle << endl;
    cout << "| EPR sMACD sideProtection: " << entryProtectionRules_smacd.sideProtection << endl;
    cout << "| EPR sMACD trendProtection: " << entryProtectionRules_smacd.trendProtection << endl;
    cout << "| EPR sMACD zeroLineTolerance: " << entryProtectionRules_smacd.zeroLineTolerance << endl;
    cout << endl;
    cout << "| EPR ORDER useProtectionRules: " << entryProtectionRules_order.useProtectionRules << endl;
    cout << "| EPR ORDER balance: " << entryProtectionRules_order.balance << endl;
    cout << "| EPR ORDER quantityStepSize: " << entryProtectionRules_order.quantityStepSize << endl;
    cout << "| EPR ORDER checkInputs: " << entryProtectionRules_order.checkInputs << endl;
    cout << "| EPR ORDER checkOrder: " << entryProtectionRules_order.checkOrder << endl;
    cout << "| EPR ORDER sameEntry: "; for (const auto& c : entryProtectionRules_order.sameEntry) {cout << c << " ";} cout << endl;
    cout << "| EPR ORDER pastEntryProtection: " << entryProtectionRules_order.pastEntryProtection << endl;
    cout << "| EPR ORDER stopSeries: " << entryProtectionRules_order.stopSeries << endl;
    cout << endl;
    cout << "| API Addr: " << apiAddr << endl;
    cout << endl;
    cout << "[Press Enter To Continue]";
    cin.ignore();
    cin.get();
    cout << endl << endl;


    if (answer == "0" || answer == "Real(Binance)") {  // Real Entry
        ifstream dataFile("./keys.test");
        if (!dataFile.is_open()) {
            cout << "| Please save the password in the \"./keys.test\" file with the \"API Key\" on the first line and the \"SECRET Key\" on the second line." << endl;
            return 1;
        }

        vector<string> APICache;
        {
            string line;
            size_t linesNumber = 0;
            while (getline(dataFile, line)) {
                linesNumber++;
                if (linesNumber > 2) {
                    break;
                }

                APICache.push_back(line);
            }

            if (APICache.size() < 2) {
                return 1;
            }
        }
        const string API_Key = APICache[0];
        const string API_Secret = APICache[1];
        APICache.clear();
        int oldPositionsSize = positions.size();
        int checkCount = 0;
        int networkErrorCount = 0;

        entryProtectionRules_order.quantityStepSize = binance::getQuantityStepSize(baseCurrency + quoteCurrency);
        entryProtectionRules_order.balance = binance::getBalance(API_Key, API_Secret, quoteCurrency, marketKind::Futures);
        binance::setFuturesSettings(API_Key, API_Secret, baseCurrency + quoteCurrency, "ISOLATED", "false", "true", 25);
        if (getMethod == "websocket") {
            string exchangeLower = baseCurrency + quoteCurrency;
            transform(exchangeLower.begin(), exchangeLower.end(), exchangeLower.begin(), ::tolower);

            thread tWebsocket(conncetWebsocket, ref(chartData), "stream.binance.com", "9443", "/ws/" + exchangeLower + "@kline_" + timeframe, ref(apiAddr), ref(networkErrorCount), true);
            tWebsocket.detach();
        }


        while (true) {
            if (getMethod == "get") {
                chartData = getChartData(apiAddr);

            } else if (getMethod.find("getUnlimited ") != std::string::npos) {
                chartData = getUnlimitedChartData(baseCurrency + quoteCurrency, timeframe, getMethod.substr(getMethod.find("getUnlimited") + 1));

            } else {
                return 1;

            }

            if (chartData.empty()) {
                networkErrorCount++;


                std::this_thread::sleep_for(std::chrono::seconds(timeToSec("1m")));
                continue;
            }
            chartData.pop_back();  // Remove the last Candle because the last Candle is open

            clearScreen();


            //entryProtectionRules_order.balance = binance::getBalance(API_Key, API_Secret, symbol, marketKind::MarketFutures);


            // Analyze Chart
            {
                analyzeChart(chartData, {true, true, false, true});
                std::vector<double> candleCloses;
                for (const auto& c : chartData) {
                    candleCloses.push_back(c.close);
                }
                sMACD::findEntry(chartData, analyzeWithMACD(candleCloses, settings_macd), findSuperTrend(chartData, settings_supertrend), positions, defaultOrderSettings, entryProtectionRules_smacd, entryProtectionRules_order);
                
                order::checkEntrys(chartData, positions);
            }


            // Entry
            if (oldPositionsSize != positions.size()) {
                vector<order::entry> newPositions;

                for (const auto& c : positions) {
                    if (c.status == order::entry::result::Open && c.entryIsOpen == false) {
                        newPositions.push_back(c);

                    }
                }


                if (!newPositions.empty()) {
                    for (const auto& c : newPositions) {
                        const WebResponse entryResponse = binance::placeFuturesOrder(API_Key, API_Secret, "OR_" + to_string(c.index), baseCurrency + quoteCurrency, "MARKET", (c.type == order::entry::direction::Long) ? "BUY" : "SELL", c.quantity, (c.type == order::entry::direction::Long) ? "LONG" : "SHORT");
                        if (entryResponse.success) {
                            binance::setTPOrSL(API_Key, API_Secret, "TP_" + to_string(c.index), baseCurrency + quoteCurrency, "TAKE_PROFIT_MARKET", (c.type == order::entry::direction::Long) ? "SELL" : "BUY", c.quantity, c.TPPrice, (c.type == order::entry::direction::Long) ? "LONG" : "SHORT");
                            binance::setTPOrSL(API_Key, API_Secret, "SL_" + to_string(c.index), baseCurrency + quoteCurrency, "STOP_MARKET", (c.type == order::entry::direction::Long ) ? "SELL" : "BUY", c.quantity, c.SLPrice, (c.type == order::entry::direction::Long) ? "LONG" : "SHORT");
                            
                        }
                        writeLogFile({"INFO", "main", "Opening New Entry"});

                        // Change Is Open
                        for (auto& p : positions) {
                            if (p.index == c.index) {
                                if (!entryResponse.success) {
                                    p.status = order::entry::result::Fail;
                                    p.entryIsOpen = false;
                                    writeLogFile({"WARNING", "main", "Failed to open Position | Index: " + to_string(p.index)});
                                }


                                p.entryIsOpen = true;
                                writeLogFile({"INFO", "main", "Opening a new Position | Index: " + to_string(p.index)});
                            }
                        }
                    }
                }


                oldPositionsSize = positions.size();
            }

            for (auto& c : positions) {
                if ((c.status == order::entry::result::TP || c.status == order::entry::result::SL) && c.entryIsOpen == true) {
                    const WebResponse openOrders = binance::getOpenOrder(API_Key, API_Secret, exchange);

                    if (openOrders.success) {
                        json data = json::parse(openOrders.body);
                        bool orderOpen = false;


                        for (const auto& order : data) {
                            if (order["clientOrderId"] == "TP_" + to_string(c.index) && order["clientOrderId"] == "SL_" + to_string(c.index)) {
                                orderOpen = true;

                            }
                        }

                        if (!orderOpen) {
                            writeLogFile({"INFO", "main", "Getting out of Position | Index: " + to_string(c.index)});
                            binance::cancelOrder(API_Key, API_Secret, "TP_" + to_string(c.index), baseCurrency + quoteCurrency);
                            binance::cancelOrder(API_Key, API_Secret, "SL_" + to_string(c.index), baseCurrency + quoteCurrency);

                            // Change Is Open
                            c.entryIsOpen = false;
                        }
                    }
                }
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
            std::this_thread::sleep_for(std::chrono::seconds(timeToSec("30s")));
        }


        return 0;
    } else if (answer == "1" || answer == "Featuretest") {  // Featuretest
        cout << sMACD::featuretest(exchange, timeframe, defaultOrderSettings, entryProtectionRules_smacd, entryProtectionRules_order, settings_macd, settings_supertrend, getMethod, false, "30s");

    } else if (answer == "2" || answer == "Backtest") {  // Backtest
        cout << sMACD::backtest(exchange, timeframe, backtestTime, defaultOrderSettings, entryProtectionRules_smacd, entryProtectionRules_order, settings_macd, settings_supertrend);

    } else {
        writeLogFile({"ERROR", "main", "No suitable option was selected."});
        cerr << "Please enter a suitable option." << endl;
        return 1;

    }


    writeLogFile({"INFO", "main", "Program ended"});
    return 0;
}
