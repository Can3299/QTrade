#include <iostream>

#define STRATEGY_USE_TESTING
#define EXTRA_USE_TIME

#include "ExtraLog.hpp"
#include "order/order.hpp"
#include "network.hpp"
#include "analysis/strategies/S_MACD/MACD.hpp"
#include "order/platform/Binance/binance.hpp"
#include "ASCIIColors.hpp"
#include "extra.hpp"

using namespace std;


ExtraLog OrderLog("./data/QTrade.log", {"immediately"});
ExtraLog NetworkLog("./data/QTrade.log", {"immediately"});
ExtraLog BinanceLog("./data/QTrade.log", {"immediately"});
ExtraLog StrategyLog("./data/QTrade.log", {"immediately"});
ExtraLog ExtraHppLog("./data/QTrade.log", {"immediately"});


int main() {
    ExtraLog log("./data/QTrade.log", {"immediately"});
    log.write({"INFO", "main", "S_MACD-Test was started."});
    string answer;


    cout << "|| Plese Select what you want to do:" << endl;
    cout << "| 0) Real(Binance)" << endl;
    cout << "| 1) Featuretest" << endl;
    cout << "| 2) Backtest" << endl;
    cout << "> ";
    cin >> answer;

    vector<Candle> chartData;
    vector<order::Entry> positions;
    string exchange = "BTC/USDC";
    string timeframe = "1m";
    string backtestTime = "1D";
    string getMethod = "get";  // get / websocket / getUnlimited
    double startBalance = 100.0;
    double startMargin = startBalance;

    string baseCurrency = exchange.substr(0, exchange.find("/"));  // Return character before "/" in "exchange"
    string quoteCurrency = exchange.substr(exchange.find("/") + 1);  // Return character after "/" in "exchange"
    
    order::Entry defaultOrderSettings;
    settings_SuperTrend settings_supertrend;
    settings_EMA settings_ema;
    settings_MACD settings_macd;
    sMACD::EntryProtection entryProtectionRules_smacd;
    order::EntryProtection entryProtectionRules_order;

    const string apiAddr = "https://api.binance.com/api/v3/klines?symbol=" + baseCurrency + quoteCurrency + "&interval=" + timeframe + "&limit=" + "1000";

    // Settings
    defaultOrderSettings.exchange = exchange;
    defaultOrderSettings.status = order::Entry::Result::Open;
    defaultOrderSettings.quantity = 0.0;
    defaultOrderSettings.entryPrice = 0.0;
    defaultOrderSettings.TPPrice = 0.0;
    defaultOrderSettings.SLPrice = 0.0;
    defaultOrderSettings.riskReward = 2.0f;
    defaultOrderSettings.riskPercentage = 1.0f;
    defaultOrderSettings.profitLoss = 0.0;

    settings_supertrend.factor = 3.0;

    settings_ema.period = 9;

    settings_macd.fastLength = 12;
    settings_macd.slowLength = 26;
    settings_macd.signalSmooth = 9;

    entryProtectionRules_smacd.useProtectionRules = true;
    entryProtectionRules_smacd.checkCandle = sMACD::EntryProtection::CurrentCandle;
    entryProtectionRules_smacd.sideProtection = true;
    entryProtectionRules_smacd.trendProtection = true;
    entryProtectionRules_smacd.zeroLineTolerance = 20.0;

    entryProtectionRules_order.riskCalculationUnit = order::EntryProtection::RiskCalculation::Balance;
    entryProtectionRules_order.balance = startBalance;
    entryProtectionRules_order.margin = startMargin;
    entryProtectionRules_order.quantityStepSize = 0.0;
    entryProtectionRules_order.insufficientFullMargin = false;
    entryProtectionRules_order.useProtectionRules = true;
    entryProtectionRules_order.checkInputs = true;
    entryProtectionRules_order.checkOrder = true;
    entryProtectionRules_order.entrySuitableDirections = {order::Entry::Direction::Long, order::Entry::Direction::Short};
    entryProtectionRules_order.sameEntry = {order::EntryProtection::SameEntryCheckType::AnalizedCande_OpenTime, order::EntryProtection::SameEntryCheckType::AnalizedCande_CloseTime};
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
    cout << "| EPR ORDER riskCalculationUnit: " << entryProtectionRules_order.riskCalculationUnit << endl;
    cout << "| EPR ORDER balance: " << entryProtectionRules_order.balance << endl;
    cout << "| EPR ORDER margin: " << entryProtectionRules_order.margin << endl;
    cout << "| EPR ORDER quantityStepSize: " << entryProtectionRules_order.quantityStepSize << endl;
    cout << "| EPR ORDER insufficientFullMargin: " << entryProtectionRules_order.insufficientFullMargin << endl;
    cout << "| EPR ORDER useProtectionRules: " << entryProtectionRules_order.useProtectionRules << endl;
    cout << "| EPR ORDER checkInputs: " << entryProtectionRules_order.checkInputs << endl;
    cout << "| EPR ORDER checkOrder: " << entryProtectionRules_order.checkOrder << endl;
    cout << "| EPR ORDER entrySuitableDirections: "; for (const auto& c : entryProtectionRules_order.entrySuitableDirections) {cout << c << " ";} cout << endl;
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
            log.write({"ERROR", "main", "The \"./keys.test\" file for secrets was not found | Please save the secrets in the \"./keys.test\" file with the \"API-KEY\" on the first line and the \"SECRET-KEY\" on the second line."});
            cout << "| Please save the password in the \"./keys.test\" file with the \"API Key\" on the first line and the \"SECRET Key\" on the second line." << endl;
            return 1;
        }


        // Get API Key/SECRET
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


        //binance::spot::setOrderSettings();

        entryProtectionRules_order.balance = binance::spot::getBalance(API_Key, API_Secret, quoteCurrency);
        entryProtectionRules_order.quantityStepSize = binance::spot::getQuantityStepSize(exchange);

        int oldPositionsSize = positions.size();
        int checkCount = 0;
        int networkErrorCount = 0;

        if (getMethod == "websocket") {
            string exchangeLower = baseCurrency + quoteCurrency;
            transform(exchangeLower.begin(), exchangeLower.end(), exchangeLower.begin(), ::tolower);

            thread tWebsocket(conncetWebsocket, ref(chartData), "stream.binance.com", "9443", "/ws/" + exchangeLower + "@kline_" + timeframe, ref(apiAddr), ref(networkErrorCount), true);
            tWebsocket.detach();
        }

        while (true) {
            entryProtectionRules_order.margin = binance::spot::getMargin(API_Key, API_Secret, quoteCurrency, binance::MarginKind::Available);

            if (getMethod == "get") {
                chartData = getChartData(apiAddr);

            } else if (getMethod.find("getUnlimited ") != string::npos) {
                chartData = getUnlimitedChartData(baseCurrency + quoteCurrency, timeframe, getMethod.substr(getMethod.find("getUnlimited") + 1));

            } else {
                return 1;

            }

            if (chartData.empty()) {
                networkErrorCount++;


                this_thread::sleep_for(chrono::seconds(timeToSec("1m")));
                continue;
            }
            chartData.pop_back();  // Remove the last Candle because the last Candle is open


            clearScreen();


            // Analyze Chart
            {
                analyzeChart(chartData, {true, true, false, true});

                vector<double> candleCloses;
                for (const auto& c : chartData) {
                    candleCloses.push_back(c.close);
                }
                sMACD::findEntry(chartData, analyzeWithMACD(candleCloses, settings_macd), findSuperTrend(chartData, settings_supertrend), positions, defaultOrderSettings, entryProtectionRules_smacd, entryProtectionRules_order);
                
                order::checkEntrys(chartData, positions);
            }


            // Real Entry
            if (oldPositionsSize != positions.size()) {
                vector<order::Entry> newPositions;

                for (const auto& c : positions) {
                    if (c.status == defaultOrderSettings.status) {
                        newPositions.push_back(c);

                    }
                }


                for (const auto& c : newPositions) {
                    const WebResponse placeOrderResponse = binance::spot::placeOrder(API_Key, API_Secret, "OR_" + to_string(c.index), exchange, ((c.direction == order::Entry::Direction::Long) ? binance::Side::Buy : binance::Side::Sell), binance::OrderType::Market, c.quantity);

                    if (placeOrderResponse.success) {
                        const WebResponse setTPOrSLResponse = binance::spot::setTPOrSL(API_Key, API_Secret, "TP-SL_" + to_string(c.index), exchange, ((c.direction == order::Entry::Direction::Long) ? binance::Side::Buy : binance::Side::Sell), c.quantity, c.TPPrice, c.SLPrice, binance::TimeInForce::GTC);
                    }


                    // Change Is Open
                    for (auto& x : positions) {
                        if (x.index == c.index) {
                            x.openTimestamp = chrono::duration_cast<chrono::milliseconds>(chrono::system_clock::now().time_since_epoch()).count();

                            if (placeOrderResponse.success) {
                                x.status = order::Entry::Result::Open;
                                log.write({"INFO", "main", "Opening a new Position | Index: " + to_string(x.index)});
                            } else {
                                x.status = order::Entry::Result::Fail;
                                x.closeTimestamp = chrono::duration_cast<chrono::milliseconds>(chrono::system_clock::now().time_since_epoch()).count();
                                log.write({"WARNING", "main", "Failed to open Position | Index: " + to_string(x.index)});
                            }
                        }
                    }
                }


                oldPositionsSize = positions.size();
            }

            for (auto& c : positions) {
                if ((c.status == order::Entry::Result::TP || c.status == order::Entry::Result::SL)) {
                    //log.write({"INFO", "main", "Getting out of Position | Index: " + to_string(c.index)});
                }
            }


            for (auto& c : chartData) {
                cout << c.index << "   " << "Feature: ";
                for (const auto& kv : c.feature) {
                    cout << "Value: " << kv.first << ", Result: ";
                    visit([](auto&& arg) {cout << arg;}, kv.second);
                    cout << "   ";
                }
                cout << "Open: " << c.open << "   " << "High: " << c.high << "   " << "Low: " << c.low << "   " << "Close: " << c.close << endl;

                c.feature.clear();
            }


            checkCount++;
            cout << order::returnStatus(positions, exchange, timeframe, entryProtectionRules_order.balance, checkCount, networkErrorCount, 0, true);
            this_thread::sleep_for(chrono::seconds(timeToSec(timeframe) / 2));
        }


        return 0;
    } else if (answer == "1" || answer == "Featuretest") {  // Featuretest
        cout << sMACD::featuretest(exchange, timeframe, defaultOrderSettings, entryProtectionRules_smacd, entryProtectionRules_order, settings_macd, settings_supertrend, getMethod, false, "30s");

    } else if (answer == "2" || answer == "Backtest") {  // Backtest
        cout << sMACD::backtest(exchange, timeframe, backtestTime, defaultOrderSettings, entryProtectionRules_smacd, entryProtectionRules_order, settings_macd, settings_supertrend);

    } else {
        log.write({"ERROR", "main", "No suitable option was selected."});
        cerr << "Please enter a suitable option." << endl;
        return 1;

    }


    log.write({"INFO", "main", "Program ended"});
    return 0;
}
