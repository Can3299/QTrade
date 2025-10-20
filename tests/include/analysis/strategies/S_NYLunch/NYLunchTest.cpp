#include <iostream>

#define USE_TESTING

#include "ExtraLog.hpp"
#include "order/order.hpp"
#include "analysis/strategies/S_NYLunch/NYLunch.hpp"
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
    string symbol = "BTCUSDC";
    string timeframe = "5m";
    string backtestTime = "10D";
    string getMethod = "get";
    double startBalance = 100.0;

    order::entry defaultOrderSettings;
    settings_Killzones settings_killzones;
    sNewYorkLunch::entryProtection entryProtectionRules_snylunch;
    order::entryProtection entryProtectionRules_order;

    const string apiAddr = "https://api.binance.com/api/v3/klines?symbol=" + symbol + "&interval=" + timeframe + "&limit=" + "1000";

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
    cout << "| Symbol: " << symbol << endl;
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
        }
        const string API_Key = !APICache.empty() ? APICache[0] : "";
        const string API_Secret = !APICache.empty() ? APICache[1] : "";
        APICache.clear();

        setFuturesSettings(API_Key, API_Secret, symbol, "ISOLATED", "false", "true", 25);

        vector<order::entry> oldPositions = positions;
        float beforeBalance = entryProtectionRules_order.balance;
        bool connectionDoOnce = false;
        int checkCount = 0;
        int networkErrorCount = 0;
        while (true) {
            checkCount++;
            cout << "\033[2J\033[H";  // Clear Screen

            if ("websocket" == "websocket") {
                if (!connectionDoOnce){
                    connectionDoOnce = true;
                    string symbolLower = symbol;
                    transform(symbolLower.begin(), symbolLower.end(), symbolLower.begin(), ::tolower);

                    thread tWebsocket(conncetWebsocket, ref(chartData), "stream.binance.com", "9443", "/ws/" + symbolLower + "@kline_" + timeframe, ref(apiAddr), ref(networkErrorCount), false);
                    tWebsocket.detach();
                    continue;
                }

                // Delete to prevent reappointments
                for (auto& c : chartData) {
                    c.feature.clear();
                }
            } else if (!connectionDoOnce) {
                chartData.clear();
                chartData = getChartData(apiAddr);
                if (chartData.empty()) {
                    cout << "Network Error" << endl;
                    networkErrorCount++;
                    continue;
                }
            }

            entryProtectionRules_order.balance = getAccountBalance(API_Key, API_Secret, symbol, "FUTURES");

            std::vector<varKillzones> killzoneData = findKillzones(chartData, settings_killzones);
            sNewYorkLunch::findEntry(chartData, killzoneData, positions, defaultOrderSettings, entryProtectionRules_snylunch, entryProtectionRules_order);
            order::checkEntrys(chartData, positions);

            // Real Trade
            if ("real" == "real") {
                //balance = getAccountBalance(API_Key, API_Secret, symbol, "FUTURES");

                if ((oldPositions.size() != positions.size()) && !positions.empty()) {
                    vector<order::entry> newPositions;

                    if (!oldPositions.empty()) {
                        set_symmetric_difference(positions.begin(), positions.end(), oldPositions.begin(), oldPositions.end(), back_inserter(newPositions));
                    } else {
                        newPositions.push_back(positions.back());
                    }

                    for (const auto& c : newPositions) {
                        if (c.status == order::entry::Open && c.entryIsOpen == false) {
                            bool entryStatus = placeFuturesOrder(API_Key, API_Secret, "OR_" + to_string(c.index), symbol, "MARKET", (c.type == order::entry::Long) ? "BUY" : "SELL", c.quantity, (c.type == order::entry::Long) ? "LONG" : "SHORT");
                            if (entryStatus) {
                                binance::setTPOrSL(API_Key, API_Secret, "TP_" + to_string(c.index), symbol, "TAKE_PROFIT_MARKET", (c.type == order::entry::Long) ? "SELL" : "BUY", c.quantity, c.TPPrice, (c.type == order::entry::Long) ? "LONG" : "SHORT");
                                binance::setTPOrSL(API_Key, API_Secret, "SL_" + to_string(c.index), symbol, "STOP_MARKET", (c.type == order::entry::Long )? "SELL" : "BUY", c.quantity, c.SLPrice, (c.type == order::entry::Long) ? "LONG" : "SHORT");
                            }
                            writeLogFile({"INFO", "main", "Opening New Entry"});

                            // Change Is Open
                            for (auto& p : positions) {
                                if (p.index == c.index) {
                                    if (!entryStatus) {
                                        p.status = order::entry::Fail;
                                        p.entryIsOpen = false;
                                        writeLogFile({"WARNING", "main", "Failed to open Position | Index: " + to_string(p.index)});
                                    }


                                    p.entryIsOpen = true;
                                    writeLogFile({"INFO", "main", "Opening a new Position| Index: " + to_string(p.index)});
                                }
                            }
                        }
                    }

                    oldPositions = positions;
                }

                for (auto& p : positions) {
                    if ((p.status == order::entry::TP || p.status == order::entry::SL) && p.entryIsOpen == true) {
                        writeLogFile({"INFO", "main", "Getting out of Position | Index: " + to_string(p.index)});
                        cancelOrder(API_Key, API_Secret, "TP_" + to_string(p.index), symbol);
                        cancelOrder(API_Key, API_Secret, "SL_" + to_string(p.index), symbol);

                        // Change Is Open
                        p.entryIsOpen = false;
                    }
                }
            }

            // Print
            for (const auto& c : chartData) {
                cout << c.index << "   "
                    << "Feature: ";
                    for (const auto& kv : c.feature) {
                        cout << "Value: " << kv.first << ", Result: ";
                        visit([](auto&& arg) {cout << arg;}, kv.second);
                        cout << "   ";
                    }
                    cout << "Open: " << c.open << "   "
                    << "High: " << c.high << "   "
                    << "Low: " << c.low << "   "
                    << "Close: " << c.close << endl;
            }


            cout << order::returnStatus(positions, symbol, timeframe, entryProtectionRules_order.balance, checkCount, networkErrorCount, 0, true);
            this_thread::sleep_for(chrono::seconds(30));
        }
        return 0;
    } else if (answer == "1" || answer == "Featuretest") {  // Featuretest
        cout << sNewYorkLunch::featuretest(symbol, timeframe, defaultOrderSettings, entryProtectionRules_snylunch, entryProtectionRules_order, settings_killzones, getMethod, "30s");

    } else if (answer == "2" || answer == "Backtest") {  // Backtest
        cout << sNewYorkLunch::backtest(symbol, timeframe, backtestTime, defaultOrderSettings, entryProtectionRules_snylunch, entryProtectionRules_order, settings_killzones);

    } else {
        writeLogFile({"ERROR", "main", "No suitable option was selected."});
        cerr << "Please enter a suitable option." << endl;
        return 1;

    }


    writeLogFile({"INFO", "main", "Program ended"});
    return 0;
}