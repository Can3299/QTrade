#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <chrono>

#include "ExtraLog.hpp"
#include "network.hpp"
#include "analysis/indicators/I_Killzones.hpp"

using namespace std;


string GlobalLogFile = "./data/QTrade.log";


int main() {
    writeLogFile({"INFO", "main", "Program started"});
    string answer;


    cout << "|| Plese Select what you want to do:" << endl;
    cout << "| 0) Featuretest" << endl;
    cout << "| 1) Backtest" << endl;
    cout << "| 2) Featuretest(Find High-Low)" << endl;
    cout << "| 3) Backtest(Find High-Low)" << endl;
    cout << "> ";
    cin >> answer;

    vector<Candle> chartData;
    string exchange = "BTC/USDC";
    string timeframe = "5m";
    string backtestTime = "1D";

    string baseCurrency = exchange.substr(0, exchange.find("/"));  // Return character before "/" in "exchange"
    string quoteCurrency = exchange.substr(exchange.find("/") + 1);  // Return character after "/" in "exchange"

    settings_Killzones settings_killzones;

    const string apiAddr = "https://api.binance.com/api/v3/klines?symbol=" + baseCurrency + quoteCurrency + "&interval=" + timeframe + "&limit=" + "900";

    // Settings
    settings_killzones.timezone = "UTC-4";
    settings_killzones.useCandleTime = settings_Killzones::OpenTime;
    settings_killzones.killzones = {
        {"Asia", "20:00", "00:00"},
        {"London", "02:00", "05:00"},
        {"NewYorkAM", "09:30", "11:00"},
        {"NewYorkLunch", "12:00", "13:00"},
        {"NewYorkPM", "13:30", "16:00"}
    };


    cout << endl << endl;
    cout << "|| Parameters Setted To:" << endl;
    cout << "| Exchange: " << exchange << endl;
    cout << "| Timeframe: " << timeframe << endl;
    cout << "| Backtest Time: " << backtestTime << endl;
    cout << endl;
    cout << "| Killzones Settings timezone: " << settings_killzones.timezone << endl;
    cout << "| Killzones Settings useCandleTime: " << settings_killzones.useCandleTime << endl;
    cout << "| Killzones Settings killzones: "; for (const auto& c : settings_killzones.killzones) {cout << c.name << "-" << c.startTime << "-" << c.endTime; cout << " ";} cout << endl;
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

            vector<varKillzones> results = findKillzones(chartData, settings_killzones);


            cout << "|| Result:" << endl;
            for (size_t i = 0; i < results.size(); i++) {
                cout << "|| " << i << " Name: " << results[i].name << endl;
                cout << "| " << " High: " << results[i].high << endl;
                cout << "| " << " Low: " << results[i].low << endl;
            }


            this_thread::sleep_for(chrono::seconds(30));  // Check every 30 seconds
        }

    } else if (answer == "1" || answer == "Backtest") {
        chartData = getUnlimitedChartData(exchange, timeframe, backtestTime);

        vector<varKillzones> results = findKillzones(chartData, settings_killzones);


        cout << "|| Result:" << endl;
        for (size_t i = 0; i < results.size(); i++) {
            cout << "|| " << i << " Name: " << results[i].name << endl;
            cout << "| " << i << " High: " << results[i].high << endl;
            cout << "| " << i << " Low: " << results[i].low << endl;
        }

    } else if (answer == "2" || answer == "Featuretest(Find High-Low)") {
        while (true) {
            chartData = getChartData(apiAddr);

            vector<varKillzones> killzoneData = findKillzones(chartData, settings_killzones);
            vector<varKillzones> results = findKillzonesHighLow(killzoneData, settings_killzones);

            cout << "|| Result:" << endl;
            for (size_t i = 0; i < results.size(); i++) {
                cout << "|| " << i << " Name: " << results[i].name << endl;
                cout << "| " << i << " High: " << results[i].high << endl;
                cout << "| " << i << " Low: " << results[i].low << endl;
            }


            this_thread::sleep_for(chrono::seconds(30));  // Check every 30 minutes
        }
    } else if (answer == "3" || answer == "Backtest(Find High-Low)") {
        chartData = getUnlimitedChartData(exchange, timeframe, backtestTime);

        vector<varKillzones> killzoneData = findKillzones(chartData, settings_killzones);
        vector<varKillzones> results = findKillzonesHighLow(killzoneData, settings_killzones);


        cout << "|| Result:" << endl;
        for (size_t i = 0; i < results.size(); i++) {
            cout << "|| " << i << " Name: " << results[i].name << endl;
            cout << "| " << i << " High: " << results[i].high << endl;
            cout << "| " << i << " Low: " << results[i].low << endl;
        }
    } else {
        cerr << "Please enter a suitable option." << endl;

    }


    writeLogFile({"INFO", "main", "Program ended"});
    return 0;
}