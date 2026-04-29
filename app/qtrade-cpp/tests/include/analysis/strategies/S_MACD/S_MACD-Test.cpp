#include <iostream>
#include <string>
#include <vector>

#define STRATEGY_USE_TESTING
#define EXTRA_USE_TIME

#include "ExtraLog.hpp"
#include "order/order.hpp"
#include "network.hpp"
#include "analysis/strategies/S_MACD/MACD.hpp"
#include "order/broker/brokers.hpp"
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

    string exchange = "BTC/USDC";
    string timeframe = "1m";
    string backtestTime = "1D";
    string getMethod = "get";  // get / websocket / getUnlimited
    double startBalance = 100.0;
    double startMargin = startBalance;

    string baseCurrency = exchange.substr(0, exchange.find("/"));  // Return character before "/" in "exchange"
    string quoteCurrency = exchange.substr(exchange.find("/") + 1);  // Return character after "/" in "exchange"
    
    order::Entry defaultOrderSettings;
    Settings_SuperTrend settings_supertrend;
    Settings_EMA settings_ema;
    Settings_MACD settings_macd;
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


    string answer;
    cout << "|| Plese select what you want to do:" << endl;
    cout << "| 0) Real" << endl;
    cout << "| 1) Featuretest" << endl;
    cout << "| 2) Backtest" << endl;
    cout << "| 3) Optimization" << endl;
    cout << "> ";
    cin >> answer;

    if (answer == "0" || answer == "Real") {
        cout << endl;
        cout << "|| Please select which broker you would like to use:" << endl;
        cout << "| 0) Binance" << endl;
        cout << "> ";
        cin >> answer;

        if (answer == "0" || answer == "Binance") {

        } else {
            cout << "|| Please enter a suitable broker.";
            return 1;
        }

    }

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


    if (answer == "0" || answer == "Binance") {  // Real Order
        ifstream dataFile("./keys.test");
        if (!dataFile.is_open()) {
            log.write({"ERROR", "main", "The \"./keys.test\" file for secrets was not found | Please save the secrets in the \"./keys.test\" file with the \"API-KEY\" on the first line and the \"SECRET-KEY\" on the second line."});
            cout << "|| Please save the password in the \"./keys.test\" file with the \"API Key\" on the first line and the \"SECRET Key\" on the second line." << endl;
            return 1;
        }


        vector<Candle> chartData;
        vector<order::Entry> positions;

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
            {
                double tempMargin = binance::spot::getMargin(API_Key, API_Secret, quoteCurrency, binance::MarginKind::Available);
                if (tempMargin != -1) {
                    entryProtectionRules_order.margin = tempMargin;
                } else {
                    networkErrorCount++;
                    log.write({"WARNING", "main", "Can not get available margin from \"binance::spot::getMargin\". | networkErrorCount: " + to_string(networkErrorCount)});
                }
            }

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
            bool newEntryFound = false;
            {
                analyzeChart(chartData, {true, true, false, true});

                vector<double> candleCloses;
                for (const auto& c : chartData) {
                    candleCloses.push_back(c.close);
                }
                auto newEntry = sMACD::findEntry(chartData, analyzeWithMACD(candleCloses, settings_macd), findSuperTrend(chartData, settings_supertrend), defaultOrderSettings, entryProtectionRules_smacd, entryProtectionRules_order);
                if (newEntry.has_value()) {
                    newEntryFound = order::addPosition(chartData, positions, *newEntry, entryProtectionRules_order);
                }

                order::checkEntrys(chartData, positions);
            }
            // Real Entry
            // if (newEntryFound && !positions.empty()) {
            //     const WebResponse placeOrderResponse = binance::spot::placeOrder(API_Key, API_Secret, "OR_" + to_string(positions.back().index), exchange, ((positions.back().direction == order::Entry::Direction::Long) ? binance::Side::Buy : binance::Side::Sell), binance::OrderType::Market, positions.back().quantity);

            //     if (placeOrderResponse.success) {
            //         const WebResponse setTPOrSLResponse = binance::spot::setTPOrSL(API_Key, API_Secret, "TP-SL_" + to_string(positions.back().index), exchange, ((positions.back().direction == order::Entry::Direction::Long) ? binance::Side::Buy : binance::Side::Sell), positions.back().quantity, positions.back().TPPrice, positions.back().SLPrice, binance::TimeInForce::GTC);
            //         positions.back().status = order::Entry::Result::Open;
            //         log.write({"INFO", "main", "Opening a new Position | Index: " + to_string(positions.back().index)});
            //     } else {
            //         positions.back().closeTimestamp = chrono::duration_cast<chrono::milliseconds>(chrono::system_clock::now().time_since_epoch()).count();
            //         log.write({"WARNING", "main", "Failed to open Position | Index: " + to_string(positions.back().index)});
            //     }

            //     newEntryFound = false;
            // }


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

            // for (auto& c : positions) {
            //     if ((c.status == order::Entry::Result::TP || c.status == order::Entry::Result::SL)) {
            //         log.write({"INFO", "main", "Getting out of Position | Index: " + to_string(c.index)});
            //     }
            // }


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
        vector<Candle> backtestChartData = getUnlimitedChartData(exchange, timeframe, backtestTime);
        if (backtestChartData.empty()) {
            StrategyLog.write({"ERROR", "MACD Backtest", "Network Error"});
            return 1;
        }

        std::vector<order::Entry> backtestPositions = sMACD::backtest(backtestChartData, defaultOrderSettings, entryProtectionRules_smacd, entryProtectionRules_order, settings_macd, settings_supertrend);


        cout << order::returnStatus(backtestPositions, exchange, timeframe, entryProtectionRules_order.balance, backtestChartData.size(), 0, 0, true) << endl;
    } else if (answer == "3" || answer == "Optimization") {  // Optimization For Parameters
        sMACD::optimization::GenerationSettings generationSettings;
        size_t populationSize = 100;
        size_t generationSize = 100;

        generationSettings.pCrossover = 0.9;
        generationSettings.pMutateField = 0.08;
        generationSettings.pMutateNode = 0.3;
        generationSettings.defaultTree.defaultOrderSettings = defaultOrderSettings;
        generationSettings.defaultTree.settings_supertrend = settings_supertrend;
        generationSettings.defaultTree.settings_ema = settings_ema;
        generationSettings.defaultTree.settings_macd = settings_macd;
        generationSettings.defaultTree.entryProtectionRules_smacd = entryProtectionRules_smacd;
        generationSettings.treeSettings.defaultOrderSettings.change = false;
            generationSettings.treeSettings.defaultOrderSettings.maxRiskReward = 5.0f;
            generationSettings.treeSettings.defaultOrderSettings.minRiskReward = 1.0f;
            generationSettings.treeSettings.defaultOrderSettings.maxRiskPercentage = 2.0f;
            generationSettings.treeSettings.defaultOrderSettings.minRiskPercentage = 0.5f;
        generationSettings.treeSettings.settings_supertrend.change = true;
            generationSettings.treeSettings.settings_supertrend.maxFactor = 4.0;
            generationSettings.treeSettings.settings_supertrend.minFactor = 2.0;
        generationSettings.treeSettings.settings_ema.change = true;
            generationSettings.treeSettings.settings_ema.maxPeriod = 11;
            generationSettings.treeSettings.settings_ema.minPeriod = 7;
        generationSettings.treeSettings.settings_macd.change = true;
            generationSettings.treeSettings.settings_macd.maxFastLength = 16;
            generationSettings.treeSettings.settings_macd.minFastLength = 8;
            generationSettings.treeSettings.settings_macd.maxSlowLength = 30;
            generationSettings.treeSettings.settings_macd.minSlowLength = 22;
            generationSettings.treeSettings.settings_macd.maxSignalSmooth = 10;
            generationSettings.treeSettings.settings_macd.minSignalSmooth = 8;
        generationSettings.treeSettings.entryProtectionRules_smacd.change = true;
            generationSettings.treeSettings.entryProtectionRules_smacd.maxZeroLineTolerance = 400.0;
            generationSettings.treeSettings.entryProtectionRules_smacd.minZeroLineTolerance = 0.0;

        auto bests = sMACD::optimization::findBestParameters(exchange, timeframe, backtestTime, populationSize, generationSize,entryProtectionRules_order, generationSettings);


        sort(bests.begin(), bests.end(), [](const sMACD::optimization::Individual& a, const sMACD::optimization::Individual& b) {
            return a.result.balanceChange > b.result.balanceChange;
        });

        if (bests.size() > 5) {
            bests.erase(bests.begin() + 5, bests.end());
        }


        cout << endl << endl;
        for (const auto& c : bests) {
            cout << "|| id: " << c.id << endl;
            cout << "| rank: " << c.rank << endl;
            cout << "| crowding: " << c.crowding << endl;
            cout << "| evaluated: " << c.evaluated << endl;
            cout << "| || gen: " << endl;
            cout << "| | || defaultOrderSettings: " << endl;
            cout << "| | | exchange: " << c.gen.defaultOrderSettings.exchange << endl;
            cout << "| | | status: " << c.gen.defaultOrderSettings.status << endl;
            cout << "| | | quantity: " << c.gen.defaultOrderSettings.quantity << endl;
            cout << "| | | entryPrice: " << c.gen.defaultOrderSettings.entryPrice << endl;
            cout << "| | | TPPrice: " << c.gen.defaultOrderSettings.TPPrice << endl;
            cout << "| | | SLPrice: " << c.gen.defaultOrderSettings.SLPrice << endl;
            cout << "| | | riskReward: " << c.gen.defaultOrderSettings.riskReward << endl;
            cout << "| | | riskPercentage: " << c.gen.defaultOrderSettings.riskPercentage << endl;
            cout << "| | || settings_supertrend: " << endl;
            cout << "| | | factor: " << c.gen.settings_supertrend.factor << endl;
            cout << "| | || settings_ema: " << endl;
            cout << "| | | period: " << c.gen.settings_ema.period << endl;
            cout << "| | || settings_macd: " << endl;
            cout << "| | | fastLength: " << c.gen.settings_macd.fastLength << endl;
            cout << "| | | slowLength: " << c.gen.settings_macd.slowLength << endl;
            cout << "| | | signalSmooth: " << c.gen.settings_macd.signalSmooth << endl;
            cout << "| | || entryProtectionRules_smacd: " << endl;
            cout << "| | | useProtectionRules: " << c.gen.entryProtectionRules_smacd.useProtectionRules << endl;
            cout << "| | | checkCandle: " << c.gen.entryProtectionRules_smacd.checkCandle << endl;
            cout << "| | | sideProtection: " << c.gen.entryProtectionRules_smacd.sideProtection << endl;
            cout << "| | | trendProtection: " << c.gen.entryProtectionRules_smacd.trendProtection << endl;
            cout << "| | | zeroLineTolerance: " << c.gen.entryProtectionRules_smacd.zeroLineTolerance << endl;
            cout << "| | |" << endl;
            cout << "| || result: " << endl;
            cout << "| | Number of Positions: " << c.result.positions.size() << endl;
            cout << "| | winrate: " << c.result.winrate << endl;
            cout << "| | balanceChange: " << startBalance << " -> " << startBalance + c.result.balanceChange << endl;
            cout << "| | totalRR: " << c.result.totalRR << endl;
            cout << "| | totalTP: " << c.result.totalTP << endl;
            cout << "| | totalSL: " << c.result.totalSL << endl;
            cout << "| | fail: " << c.result.fail << endl;
            cout << endl;

        }
    } else {
        log.write({"ERROR", "main", "No suitable option was selected."});
        cerr << "Please enter a suitable option." << endl;
        return 1;

    }


    log.write({"INFO", "main", "Program ended"});
    return 0;
}
