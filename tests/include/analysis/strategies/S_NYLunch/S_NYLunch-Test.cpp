#include <iostream>

#define STRATEGY_USE_TESTING

#include "ExtraLog.hpp"
#include "order/order.hpp"
#include "analysis/strategies/S_NYLunch/NYLunch.hpp"
#include "order/platform/Binance/binance.hpp"

using namespace std;


string GlobalLogFile = "./data/QTrade.log";


int main() {
    log.write({"INFO", "main", "Program started"});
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
    string timeframe = "5m";
    string backtestTime = "10D";
    string getMethod = "get";  // get / websocket / getUnlimited
    double startBalance = 100.0;

    string baseCurrency = exchange.substr(0, exchange.find("/"));  // Return character before "/" in "exchange"
    string quoteCurrency = exchange.substr(exchange.find("/") + 1);  // Return character after "/" in "exchange"

    order::entry defaultOrderSettings;
    settings_Killzones settings_killzones;
    sNewYorkLunch::entryProtection entryProtectionRules_snylunch;
    order::entryProtection entryProtectionRules_order;

    const string apiAddr = "https://api.binance.com/api/v3/klines?symbol=" + baseCurrency + quoteCurrency + "&interval=" + timeframe + "&limit=" + "1000";

    // Settings
    defaultOrderSettings.quantity = 0.0;
    defaultOrderSettings.TPPrice = 0.0;
    defaultOrderSettings.SLPrice = 0.0;
    defaultOrderSettings.riskReward = 2.0f;
    defaultOrderSettings.riskPercentage = 1.0f;

    settings_killzones.timezone = "UTC-4";
    settings_killzones.useCandleTime = settings_Killzones::CloseTime;
    settings_killzones.killzones = {
        {"Asia", "20:00", "00:00"},
        {"London", "02:00", "05:00"},
        {"NewYorkAM", "09:30", "11:00"},
        {"NewYorkLunch", "12:00", "13:00"},
        {"NewYorkPM", "13:30", "16:00"}
    };

    entryProtectionRules_snylunch.I_KillzoneSettings = settings_killzones;
    entryProtectionRules_snylunch.lunchKillzoneName = "NewYorkLunch";
    entryProtectionRules_snylunch.tpType = sNewYorkLunch::entryProtection::LunchHighLow;
    entryProtectionRules_snylunch.useProtectionRules = true;
    entryProtectionRules_snylunch.lookCandleCloses = true;

    entryProtectionRules_order.useProtectionRules = true;
    entryProtectionRules_order.balance = startBalance;
    entryProtectionRules_order.quantityStepSize = 0.0;
    entryProtectionRules_order.checkInputs = true;
    entryProtectionRules_order.checkOrder = true;
    entryProtectionRules_order.sameEntry = {order::entryProtection::AnalizedCandeOpenTime};  // order::entryProtection::AnalizedCandeCloseTime
    entryProtectionRules_order.pastEntryProtection = 10;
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
    cout << "| Killzones Settings timezone: " << settings_killzones.timezone << endl;
    cout << "| Killzones Settings useCandleTime: " << settings_killzones.useCandleTime << endl;
    cout << "| Killzones Settings killzones: "; for (const auto& c : settings_killzones.killzones) {cout << c.name << "-" << c.startTime << "-" << c.endTime; cout << " ";} cout << endl;
    cout << endl;
    cout << "| EPR sNYLunch I_KillzoneSettings: " << "settings_killzones" << endl;
    cout << "| EPR sNYLunch lunchKillzoneName: " << entryProtectionRules_snylunch.lunchKillzoneName << endl;
    cout << "| EPR sNYLunch tpType: " << entryProtectionRules_snylunch.tpType << endl;
    cout << "| EPR sNYLunch useProtectionRules: " << entryProtectionRules_snylunch.useProtectionRules << endl;
    cout << "| EPR sNYLunch lookCandleCloses: " << entryProtectionRules_snylunch.lookCandleCloses << endl;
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

    } else if (answer == "1" || answer == "Featuretest") {  // Featuretest
        cout << sNewYorkLunch::featuretest(exchange, timeframe, defaultOrderSettings, entryProtectionRules_snylunch, entryProtectionRules_order, settings_killzones, getMethod, "30s");

    } else if (answer == "2" || answer == "Backtest") {  // Backtest
        cout << sNewYorkLunch::backtest(exchange, timeframe, backtestTime, defaultOrderSettings, entryProtectionRules_snylunch, entryProtectionRules_order, settings_killzones);

    } else {
        log.write({"ERROR", "main", "No suitable option was selected."});
        cerr << "Please enter a suitable option." << endl;
        return 1;

    }


    log.write({"INFO", "main", "Program ended"});
    return 0;
}