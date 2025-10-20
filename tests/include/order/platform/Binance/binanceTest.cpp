#include <iostream>
#include <string>
#include <vector>

#include "order/platform/Binance/binance.hpp"

// -lcurl -lssl -lcrypto -lboost_system

using namespace std;


string GlobalLogFile = "./data/QTrade.log";


int main() {
    writeLogFile({"INFO", "main", "Program started"});
    string answer;


    cout << "|| Select the function you want to use: " << endl;
    cout << "| 0) getBalance(std::string API_Key, std::string API_Secret, std::string symbol, marketKind marketType)" << endl;
    cout << "| 1) getMargin(std::string API_Key, std::string API_Secret, std::string symbol, marketKind marketType, marginKind marginType)" << endl;
    cout << "| 2) getQuantityStepSize(std::string& symbol)" << endl;
    cout << "| 3) getOpenOrder()" << endl;
    cout << "| 4) setSpotSettings(std::string API_key, std::string API_Secret, std::string symbol, std::string marginType = \"ISOLATED\", std::string assetMode = \"false\", std::string positionMode = \"true\")" << endl;
    cout << "| 5) setFuturesSettings(std::string API_key, std::string API_Secret, std::string symbol, std::string marginType = \"ISOLATED\", std::string assetMode = \"false\", std::string positionMode = \"true\", int leverage = 10)" << endl;
    cout << "| 6) placeSpotOrder()" << endl;
    cout << "| 7) placeFuturesOrder()" << endl;
    cout << "| 8) setTPOrSL()" << endl;
    cout << "| 9) cancelOrder()" << endl;
    cout << "| 10) closeOrder()" << endl;
    cout << "> ";
    cin >> answer;
    cout << endl;

    if (answer == "0") {
        // getBalance()
        string API_Key, API_Secret, symbol, marketType;
        cout << "| Enter API Key: "; cin >> API_Key;
        cout << "| Enter API Secret: "; cin >> API_Secret;
        cout << "| Enter Symbol (e.g. USDC): "; cin >> symbol;
        cout << "| Enter Market Type (Spot/Futures): "; cin >> marketType;
        cout << endl;

        marketKind marketTypeVar;

        if (marketType == "Spot") {
            marketTypeVar = marketKind::Spot;

        } else if (marketType == "Futures") {
            marketTypeVar = marketKind::Futures;

        } else {
            cout << "|| Please enter a suitable marketType." << endl;
            return 1;
        }

        cout << "[Press Enter To Continue]";
        cin.ignore();
        cin.get();


        cout << endl;
        cout << "|| Result: " << endl;
        cout << "| " << binance::getBalance(API_Key, API_Secret, symbol, marketTypeVar);
    } else if (answer == "1") {
        // getMargin()
        string API_Key, API_Secret, symbol, marketType, marginType;
        cout << "| Enter API Key: "; cin >> API_Key;
        cout << "| Enter API Secret: "; cin >> API_Secret;
        cout << "| Enter Symbol (e.g. USDC): "; cin >> symbol;
        cout << "| Enter Market Type (Spot/Futures): "; cin >> marketType;
        cout << "| Enter Margin Type (Total/Available/Locked): "; cin >> marginType;
        cout << endl;

        marketKind marketTypeVar;
        marginKind marginTypeVar;

        if (marketType == "Spot") {
            marketTypeVar = marketKind::Spot;

        } else if (marketType == "Futures") {
            marketTypeVar = marketKind::Futures;

        } else {
            cout << "|| Please enter a suitable marketType." << endl;
            return 1;
        }

        if (marginType == "Total") {
            marginTypeVar = marginKind::Total;

        } else if (marginType == "Available") {
            marginTypeVar = marginKind::Available;

        } else if (marginType == "Locked") {
            marginTypeVar = marginKind::Locked;

        }

        cout << "[Press Enter To Continue]";
        cin.ignore();
        cin.get();


        cout << endl;
        cout << "|| Result: " << endl;
        cout << "| " << binance::getMargin(API_Key, API_Secret, symbol, marketTypeVar, marginTypeVar);
    } else if (answer == "2") {
        // getQuantityStepSize()
        string exchange;
        cout << "| Enter exchange (e.g. BTC/USDC): "; cin >> exchange;


        cout << "[Press Enter To Continue]";
        cin.ignore();
        cin.get();


        cout << endl;
        cout << "|| Result: " << endl;
        cout << "| " << binance::getQuantityStepSize(exchange);
    } else if (answer == "3") {
        // getOpenOrder()
        string API_Key, API_Secret, exchange;
        cout << "| Enter API Key: "; cin >> API_Key;
        cout << "| Enter API Secret: "; cin >> API_Secret;
        cout << "| Enter Exchange (e.g. BTC/USDC): "; cin.ignore(); std::getline(cin, exchange);

        cout << "[Press Enter To Continue]";
        cin.ignore();
        cin.get();


        WebResponse result = binance::getOpenOrder(API_Key, API_Secret, exchange);

        cout << endl;
        cout << "|| Result: " << endl;
        cout << "| WebResponse success: " << result.success << endl;
        cout << "| WebResponse httpCode: " << result.httpCode << endl;
        cout << "| WebResponse body: " << result.body << endl;
        cout << "| WebResponse errorMsg: " << result.errorMsg << endl;
    } else if (answer == "4") {
        // setSpotSettings()
        string API_Key, API_Secret, exchange, marginType, assetMode, positionMode;
        int leverage;
        cout << "| Enter API Key: "; cin >> API_Key;
        cout << "| Enter API Secret: "; cin >> API_Secret;
        cout << "| Enter Exchange (): "; cin >> exchange;
        cout << "| Enter Margin Type (): "; cin >> marginType;
        cout << "| Enter Asset Mode (): "; cin >> assetMode;
        cout << "| Enter Position Mode (): "; cin >> positionMode;
        cout << endl;

        cout << "[Press Enter To Continue]";
        cin.ignore();
        cin.get();


        vector<WebResponse> result = binance::setFuturesSettings(API_Key, API_Secret, exchange, marginType, assetMode, positionMode);

        cout << endl;
        cout << "|| Result: " << endl;
        for (size_t i = 0; i < result.size(); i++) {
            const auto& c = result[i];

            cout << "| " << i << " WebResponse success: " << c.success << endl;
            cout << "| " << i << " WebResponse httpCode: " << c.httpCode << endl;
            cout << "| " << i << " WebResponse body: " << c.body << endl;
            cout << "| " << i << " WebResponse errorMsg: " << c.errorMsg << endl;
        }
    } else if (answer == "5") {
        // setFuturesSettings()
        string API_Key, API_Secret, exchange, marginType, assetMode, positionMode;
        int leverage;
        cout << "| Enter API Key: "; cin >> API_Key;
        cout << "| Enter API Secret: "; cin >> API_Secret;
        cout << "| Enter Exchange (e.g. BTC/USDC): "; cin >> exchange;
        cout << "| Enter Margin Type (ISOLATED/CROSSED): "; cin >> marginType;
        cout << "| Enter Asset Mode (false/true): "; cin >> assetMode;
        cout << "| Enter Position Mode (true/false): "; cin >> positionMode;
        cout << "| Enter Leverage (e.g 10): "; cin >> leverage;
        cout << endl;

        cout << "[Press Enter To Continue]";
        cin.ignore();
        cin.get();


        vector<WebResponse> result = binance::setFuturesSettings(API_Key, API_Secret, exchange, marginType, assetMode, positionMode, leverage);

        cout << endl;
        cout << "|| Result: " << endl;
        for (size_t i = 0; i < result.size(); i++) {
            const auto& c = result[i];

            cout << "| " << i << " WebResponse success: " << c.success << endl;
            cout << "| " << i << " WebResponse httpCode: " << c.httpCode << endl;
            cout << "| " << i << " WebResponse body: " << c.body << endl;
            cout << "| " << i << " WebResponse errorMsg: " << c.errorMsg << endl;
        }
    } else if (answer == "6") {
        // placeSpotOrder()
        string API_Key, API_Secret, exchange, side, orderType, quantity, Lprice, LtimeInForce;
        cout << "| Enter API Key: "; cin >> API_Key;
        cout << "| Enter API Secret: "; cin >> API_Secret;
        cout << "| Enter Exchange (): "; cin >> exchange;
        cout << "| Enter Side (): "; cin >> side;
        cout << "| Enter Order Type (): "; cin >> orderType;
        cout << "| Enter Quantity (): "; cin >> quantity;
        cout << "| Enter Limit Price (): "; cin >> Lprice;
        cout << "| Enter Time In Force (): "; cin >> LtimeInForce;
        cout << endl;

        cout << "[Press Enter To Continue]";
        cin.ignore();
        cin.get();


        WebResponse result = binance::placeSpotOrder(API_Key, API_Secret, exchange, side, orderType, quantity, Lprice, LtimeInForce);

        cout << endl;
        cout << "|| Result: " << endl;
        cout << "| WebResponse success: " << result.success << endl;
        cout << "| WebResponse httpCode: " << result.httpCode << endl;
        cout << "| WebResponse body: " << result.body << endl;
        cout << "| WebResponse errorMsg: " << result.errorMsg << endl;
    } else if (answer == "7") {
        // placeFuturesOrder()
        string API_Key, API_Secret, orderId, exchange, orderType, side, positionSide;
        double quantity;
        cout << "| Enter API Key: "; cin >> API_Key;
        cout << "| Enter API Secret: "; cin >> API_Secret;
        cout << "| Enter Order ID (e.g. OR_1): "; cin >> orderId;
        cout << "| Enter Exchange (e.g. BTC/USDC): "; cin >> exchange;
        cout << "| Enter Order Type (e.g MARKET): "; cin >> orderType;
        cout << "| Enter Side (BUY/SELL): "; cin >> side;
        cout << "| Enter Quantity (e.g. 1.0): "; cin >> quantity;
        cout << "| Enter Position Side (BOTH/LONG/SHORT): "; cin >> positionSide;
        cout << endl;

        cout << "[Press Enter To Continue]";
        cin.ignore();
        cin.get();


        WebResponse result = binance::placeFuturesOrder(API_Key, API_Secret, orderId, exchange, orderType, side, quantity, positionSide); 

        cout << endl;
        cout << "|| Result: " << endl;
        cout << "| WebResponse success: " << result.success << endl;
        cout << "| WebResponse httpCode: " << result.httpCode << endl;
        cout << "| WebResponse body: " << result.body << endl;
        cout << "| WebResponse errorMsg: " << result.errorMsg << endl;
    } else if (answer == "8") {
        // setTPOrSL()
        string API_Key, API_Secret, orderId, exchange, orderType, side, positionSide, timeInForce;
        double quantity, stopPrice;
        cout << "| Enter API Key: "; cin >> API_Key;
        cout << "| Enter API Secret: "; cin >> API_Secret;
        cout << "| Enter Order ID (e.g. TP_1-SL_1): "; cin >> orderId;
        cout << "| Enter Exchange (e.g. BTC/USDC): "; cin >> exchange;
        cout << "| Enter Order Type (e.g. TAKE_PROFIT_MARKET-STOP_MARKET): "; cin >> orderType;
        cout << "| Enter Side (BUY/SELL): "; cin >> side;
        cout << "| Enter Quantity (e.g. 1.0): "; cin >> quantity;
        cout << "| Enter Stop Price (e.g. 100.000): "; cin >> stopPrice;
        cout << "| Enter Position Side (BOTH/LONG/SHORT): "; cin >> positionSide;
        cout << "| Enter Time In Force (GTC/IOC/FOK): "; cin >> timeInForce;
        cout << endl;

        cout << "[Press Enter To Continue]";
        cin.ignore();
        cin.get();


        WebResponse result = binance::setTPOrSL(API_Key, API_Secret, orderId, exchange, orderType, side, quantity, stopPrice, positionSide, timeInForce);

        cout << endl;
        cout << "|| Result: " << endl;
        cout << "| WebResponse success: " << result.success << endl;
        cout << "| WebResponse httpCode: " << result.httpCode << endl;
        cout << "| WebResponse body: " << result.body << endl;
        cout << "| WebResponse errorMsg: " << result.errorMsg << endl;
    } else if (answer == "9") {
        // cancelOrder()
        string API_Key, API_Secret, orderId, exchange;
        cout << "| Enter API Key: "; cin >> API_Key;
        cout << "| Enter API Secret: "; cin >> API_Secret;
        cout << "| Enter Order ID (e.g. OR_1-TP_1-SL_1): "; cin >> orderId;
        cout << "| Enter Exchange (e.g. BTC/USDC): "; cin >> exchange;
        cout << endl;

        cout << "[Press Enter To Continue]";
        cin.ignore();
        cin.get();


        WebResponse result = binance::cancelOrder(API_Key, API_Secret, orderId, exchange);

        cout << endl;
        cout << "|| Result: " << endl;
        cout << "| WebResponse success: " << result.success << endl;
        cout << "| WebResponse httpCode: " << result.httpCode << endl;
        cout << "| WebResponse body: " << result.body << endl;
        cout << "| WebResponse errorMsg: " << result.errorMsg << endl;
    } else if (answer == "10") {
        // closeOrder()
        binance::closeOrder();
    } else {
        cout << "Invalid option." << endl;
        return 1;
    }


    writeLogFile({"INFO", "main", "Program ended"});
    return 0;
}
