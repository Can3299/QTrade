#include <iostream>
#include <string>
#include <thread>
#include <fstream>

#define EXTRA_USE_TIME
#define STRATEGY_USE_TESTING

#include "communication/C_Telegram.hpp"
#include "extra.hpp"
#include "order/order.hpp"
#include "analysis/strategies/S_MACD/MACD.hpp"

using namespace std;


ExtraLog OrderLog("./data/QTrade.log", {"immediately"});
ExtraLog NetworkLog("./data/QTrade.log", {"immediately"});
ExtraLog StrategyLog("./data/QTrade.log", {"immediately"});
ExtraLog ExtraHppLog("./data/QTrade.log", {"immediately"});

namespace comm {
    string GlobalAPIUrlWithToken = "https://api.telegram.org/bot";
}


void featureTestMACD(const std::string& exchange, const std::string& timeframe, vector<order::Entry>& positions, order::Entry& defaultOrderSettings, sMACD::EntryProtection& entryProtectionRules, const order::EntryProtection& entryProtectionRules_order, settings_MACD& settings_macd, settings_SuperTrend& settings_supertrend, const std::string controlTime = "30s") {
    std::vector<Candle> chartData;
    int networkErrorCount = 0;
    int checkCount = 0;

    while (true) {
        // Get Chart Data
        chartData.clear();
        chartData = getUnlimitedChartData(exchange, timeframe, "2h");

        if (chartData.empty()) {
            networkErrorCount++;


            this_thread::sleep_for(chrono::seconds(timeToSec(controlTime)));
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
        this_thread::sleep_for(chrono::seconds(timeToSec(controlTime)));
    }
}


int main(int argc, char* argv[]) {
    // Check arguments
    // -h / --help      // Provides information about the operation of the program
    // -u / --url       // Specifies the URL to which the request will be sent
    // -t / --token     // Specifies the token so that request can be sent
    // --tokenFile      // Specifies the path to the token file to be securely accessed
    for (size_t i = 0; i < argc; i++) {
        string arg = argv[i];

        if (arg == "-h" || arg == "--help") {
            cout << "QTrade comm::telegram Test Program" << endl;
            cout << "// -h / --help      // Provides information about the operation of the program" << endl;
            cout << "// -t / --token     // Specifies the token so that request can be sent" << endl;
            cout << "// --tokenFile      // Specifies the path to the token file to be securely accessed" << endl;
            cout << "//" << endl;


            return 0;

        } else if (arg == "-u" || arg == "--url") {
            comm::GlobalAPIUrlWithToken.insert(0, argv[i + 1]);

        } else if (arg == "-t" || arg == "--token") {
            comm::GlobalAPIUrlWithToken += argv[i + 1];

        } else if (arg == "--tokenFile") {
            ifstream secretFile(argv[i + 1]);
            if (!secretFile.is_open()) {
                cerr << "The file specified by \"--tokenFile\" could not be opened." << endl;
                return 1;
            }

            {
                string token;
                getline(secretFile, token);
                comm::GlobalAPIUrlWithToken += token;
            }

        }
    }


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
    int64_t lastUpdateID = 0;
    vector<comm::result> users = comm::getUpdates(lastUpdateID, comm::GlobalAPIUrlWithToken);

    if (users.empty()) {
        cout << "Users empty" << endl;
        return 1;
    }
    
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


    int checkCount = 0;
    int networkErrorCount = 0;


    comm::sendMessage("Manuel testing started\n\nResults may not be real or logical\n!PLEASE DO NOT COPY ENTRYS!", users.back(), "&reply_to_message_id=" + std::to_string(users.back().message.message_id));


    int oldPositionsSize = positions.size();
    thread t1(featureTestMACD, ref(exchange), ref(timeframe), ref(positions), ref(defaultOrderSettings), ref(entryProtectionRules_smacd), ref(entryProtectionRules_order), ref(settings_macd), ref(settings_supertrend), "30s");
    t1.detach();

    while (true) {
        if (oldPositionsSize != positions.size()) {
            string messageText = order::returnStatus(positions, exchange, timeframe, startBalance, checkCount, networkErrorCount, 3, true);
            comm::sendMessage(messageText, users.back(), "&reply_to_message_id=" + std::to_string(users.back().message.message_id));
            oldPositionsSize = positions.size();
        }

        checkCount++;
        cout << "Checked / PositionSize: " << positions.size() << " / OldSize: " << oldPositionsSize << endl;
        this_thread::sleep_for(chrono::seconds(timeToSec(timeframe) / 2));
    }
}