#include <iostream>
#include <thread>
#include <chrono>

#include "ExtraLog.hpp"
#include "network.hpp"
#include "order/order.hpp"
#include "analysis/indicators/I_DailyBias.hpp"

using namespace std;


string GlobalLogFile = "./data/QTrade.log";


int main() {
    writeLogFile({"INFO", "main", "Program started"});
    string answer;


    cout << "|| Plese Select what you want to do:" << endl;
    cout << "| 0) Featuretest" << endl;
    cout << "| 1) Backtest" << endl;
    cout << "> ";
    cin >> answer;

    vector<Candle> chartData;
    vector<order::entry> positions;
    string exchange = "BTC/USDC";
    string timeframe = "1d";
    string getMethod = "get";
    string backtestTime = "10D";

    string baseCurrency = exchange.substr(0, exchange.find("/"));  // Return character before "/" in "exchange"
    string quoteCurrency = exchange.substr(exchange.find("/") + 1);  // Return character after "/" in "exchange"

    settings_DailyBias settings_DailyBias;

    const string apiAddr = "https://api.binance.com/api/v3/klines?symbol=" + baseCurrency + quoteCurrency + "&interval=" + timeframe + "&limit=" + "900";

    // Settings
    settings_DailyBias.biasTolerance = 0.0;
    settings_DailyBias.useATXProtection = false;
    settings_DailyBias.useSweepAsReversal = false;


    cout << endl << endl;
    cout << "|| Parameters Setted To:" << endl;
    cout << "| Exchange: " << exchange << endl;
    cout << "| Timeframe: " << timeframe << endl;
    cout << "| Get Method: " << getMethod << endl;
    cout << endl;
    cout << "| Daily Bias Settings biasTolerance: " << settings_DailyBias.biasTolerance << endl;
    cout << "| Daily Bias Settings useATXProtection: " << settings_DailyBias.useATXProtection << endl;
    cout << "| Daily Bias Settings useSweepAsReversal: " << settings_DailyBias.useSweepAsReversal << endl;
    cout << endl;
    cout << "| API Addr: " << apiAddr << endl;
    cout << endl;
    cout << "[Press Enter To Continue]";
    cin.ignore();
    cin.get();
    cout << endl << endl;


    if (answer == "0" || answer == "Featuretest") {
        while (true) {
            chartData = getChartData(apiAddr);

            vector<varDailyBias> results = findDailyBias(chartData, settings_DailyBias);

            cout << "|| Result:" << endl;
            for (size_t i = 0; i < results.size(); i++) {
                cout << "| " << i << " Bias: " << results[i].bias << endl;
            }


            this_thread::sleep_for(chrono::seconds(30));  // Check every 30 minutes
        }

    } else if (answer == "1" || answer == "Backtest") {
        chartData = getUnlimitedChartData(exchange, timeframe, backtestTime);

        vector<varDailyBias> results = findDailyBias(chartData, settings_DailyBias);

        cout << "|| Result:" << endl;
        for (size_t i = 0; i < results.size(); i++) {
            cout << "| " << i << " Bias: " << results[i].bias << endl;
        }

    } else {
        cerr << "Please enter a suitable option." << endl;

    }


    writeLogFile({"INFO", "main", "Program ended"});
    return 0;
}