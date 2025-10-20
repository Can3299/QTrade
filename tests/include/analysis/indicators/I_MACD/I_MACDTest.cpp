#include <iostream>
#include <string>
#include <vector>

#include "ExtraLog.hpp"
#include "network.hpp"
#include "analysis/indicators/I_MACD.hpp"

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
    string exchange = "BTC/USDC";
    string timeframe = "1m";
    string backtestTime = "1D";

    string baseCurrency = exchange.substr(0, exchange.find("/"));  // Return character before "/" in "exchange"
    string quoteCurrency = exchange.substr(exchange.find("/") + 1);  // Return character after "/" in "exchange"

    settings_EMA settings_ema;
    settings_MACD settings_macd;

    const string apiAddr = "https://api.binance.com/api/v3/klines?symbol=" + baseCurrency + quoteCurrency + "&interval=" + timeframe + "&limit=" + "900";

    // Settings
    settings_ema.period = 9;

    settings_macd.fastLength = 12;
    settings_macd.slowLength = 26;
    settings_macd.signalSmooth = 9;

    cout << endl << endl;
    cout << "|| Parameters Setted To:" << endl;
    cout << "| Exchange: " << exchange << endl;
    cout << "| Timeframe: " << timeframe << endl;
    cout << "| Backtest Time: " << backtestTime << endl;
    cout << endl;
    cout << "| EMA Settings period: " << settings_ema.period << endl;
    cout << endl;
    cout << "| MACD Settings fastLength: " << settings_macd.fastLength << endl;
    cout << "| MACD Settings signalSmooth: " << settings_macd.signalSmooth << endl;
    cout << "| MACD Settings slowLength: " << settings_macd.slowLength << endl;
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

            vector<double> candleCloses;
            for (const auto& c : chartData) {
                candleCloses.push_back(c.close);
            }

            vector<varMACD> results = analyzeWithMACD(candleCloses, settings_macd);


            cout << "|| Result:" << endl;
            cout << "|| <candleIndex>  <histogram> <macdLine> <signalLine>" << endl;
            for (size_t i = 0; i < results.size(); i++) {
                const auto& macdCandle = results[i];

                cout << "|| " << i << "  " << macdCandle.histogram << " " << macdCandle.macdLine << " " << macdCandle.signalLine << endl;
            }


            this_thread::sleep_for(chrono::seconds(15));  // Check every 15 seconds
        }
    } else if (answer == "1" || answer == "Backtest") {
        chartData = getUnlimitedChartData(exchange, timeframe, backtestTime);

        vector<double> candleCloses;
        for (const auto& c : chartData) {
            candleCloses.push_back(c.close);
        }

        vector<varMACD> results = analyzeWithMACD(candleCloses, settings_macd);


        cout << "|| Result:" << endl;
        cout << "|| <candleIndex>  <histogram> <macdLine> <signalLine>" << endl;
        for (size_t i = 0; i < results.size(); i++) {
            const auto& macdCandle = results[i];

            cout << "|| " << i << "  " << macdCandle.histogram << " " << macdCandle.macdLine << " " << macdCandle.signalLine << endl;
        }
    }


    writeLogFile({"INFO", "main", "Program ended"});
    return 0;
}