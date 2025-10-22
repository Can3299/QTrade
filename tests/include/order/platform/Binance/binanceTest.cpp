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
    cout << "| 0) getBalance(string API_Key, string API_Secret, string symbol, marketKind marketType)" << endl;
    cout << "| 1) getMargin(string API_Key, string API_Secret, string symbol, const marketKind marketType, marginKind marginType))" << endl;
    cout << "| 2) getQuantityStepSize(string exchange, marketKind marketType)" << endl;
    cout << "| 3) getOpenOrder(string API_Key, string API_Secret, marketKind marketType, string exchange = "")" << endl;
    cout << "| 4) setSpotSettings()" << endl;
    cout << "| 5) setFuturesSettings()" << endl;
    cout << "| 6) placeSpotOrder(string API_key, string API_Secret, string orderId, string exchange, OrderType orderType, Side side,  double quantity)" << endl;
    cout << "| 7) placeSpotOcoOrder(string API_key, string API_Secret, string orderId, string exchange, Side orderSide, OrderType orderType, double quantity, double tpPrice, double slPrice)" << endl;
    cout << "| 8) placeFuturesOrder()" << endl;
    cout << "| 9) setTPOrSL()" << endl;
    cout << "| 10) cancelOrder()" << endl;
    cout << "| 11) closeOrder()" << endl;
    cout << "|" << endl;
    cout << "| 12) checkResponse(WebResponse response)" << endl;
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

        binance::marketKind marketTypeVar;

        if (marketType == "Spot") {
            marketTypeVar = binance::marketKind::Spot;

        } else if (marketType == "Futures") {
            marketTypeVar = binance::marketKind::Futures;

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

        binance::marketKind marketTypeVar;
        binance::marginKind marginTypeVar;

        if (marketType == "Spot") {
            marketTypeVar = binance::marketKind::Spot;

        } else if (marketType == "Futures") {
            marketTypeVar = binance::marketKind::Futures;

        } else {
            cout << "|| Please enter a suitable marketType." << endl;
            return 1;
        }

        if (marginType == "Total") {
            marginTypeVar = binance::marginKind::Total;

        } else if (marginType == "Available") {
            marginTypeVar = binance::marginKind::Available;

        } else if (marginType == "Locked") {
            marginTypeVar = binance::marginKind::Locked;

        }

        cout << "[Press Enter To Continue]";
        cin.ignore();
        cin.get();


        cout << endl;
        cout << "|| Result: " << endl;
        cout << "| " << binance::getMargin(API_Key, API_Secret, symbol, marketTypeVar, marginTypeVar);
    } else if (answer == "2") {
        // getQuantityStepSize()
        string exchange, marketType;
        cout << "| Enter exchange (e.g. BTC/USDC): "; cin.ignore(); getline(cin, exchange);
        cout << "| Enter Market Type (Spot/Futures): "; cin >> marketType;

        binance::marketKind marketTypeVar;

        if (marketType == "Spot") {
            marketTypeVar = binance::marketKind::Spot;

        } else if (marketType == "Futures") {
            marketTypeVar = binance::marketKind::Futures;

        } else {
            cout << "|| Please enter a suitable marketType." << endl;
            return 1;
        }

        cout << "[Press Enter To Continue]";
        cin.ignore();
        cin.get();


        cout << endl;
        cout << "|| Result: " << endl;
        cout << "| " << binance::getQuantityStepSize(exchange, marketTypeVar);
    } else if (answer == "3") {
        // getOpenOrder()
        string API_Key, API_Secret, marketType, exchange;
        cout << "| Enter API Key: "; cin >> API_Key;
        cout << "| Enter API Secret: "; cin >> API_Secret;
        cout << "| Enter Market Type (Spot/Futures): "; cin >> marketType;
        cout << "| Enter Exchange (e.g. BTC/USDC): "; cin.ignore(); getline(cin, exchange);

        binance::marketKind marketTypeVar;

        if (marketType == "Spot") {
            marketTypeVar = binance::marketKind::Spot;

        } else if (marketType == "Futures") {
            marketTypeVar = binance::marketKind::Futures;

        } else {
            cout << "|| Please enter a suitable marketType." << endl;
            return 1;
        }

        cout << "[Press Enter To Continue]";
        cin.ignore();
        cin.get();


        WebResponse result = binance::getOpenOrder(API_Key, API_Secret, marketTypeVar, exchange);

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
        string API_Key, API_Secret, orderId, exchange, orderSide, orderType;
        double quantity;
        cout << "| Enter API Key: "; cin >> API_Key;
        cout << "| Enter API Secret: "; cin >> API_Secret;
        cout << "| Enter Order ID (e.g. OR_1): "; cin >> orderId;
        cout << "| Enter Exchange (e.g. BTC/USDC): "; cin >> exchange;
        cout << "| Enter Order Type (e.g. Market): "; cin >> orderType;
        cout << "| Enter Side (Buy/Sell): "; cin >> orderSide;
        cout << "| Enter Quantity (e.g. 1.0): "; cin >> quantity;
        cout << endl;

        binance::OrderType orderTypeVar;
        binance::Side orderSideVar;

        if (orderType == "Market") {
            orderTypeVar = binance::OrderType::Market;

        } else if (orderType == "Limit") {
            orderTypeVar = binance::OrderType::Limit;

        } else if (orderType == "Limit_Maker") {
            orderTypeVar = binance::OrderType::Limit_Maker;

        } else if (orderType == "Take_Profit") {
            orderTypeVar = binance::OrderType::Take_Profit;

        } else if (orderType == "Stop_Loss") {
            orderTypeVar = binance::OrderType::Stop_Loss;

        } else if (orderType == "Stop_Loss_Limit") {
            orderTypeVar = binance::OrderType::Stop_Loss_Limit;

        } else {
            cout << "|| Please enter a suitable orderType." << endl;
            return 1;
        }

        if (orderSide == "Buy") {
            orderSideVar = binance::Side::Buy;

        } else if (orderSide == "Sell") {
            orderSideVar = binance::Side::Sell;

        } else {
            cout << "|| Please enter a suitable side." << endl;
            return 1;
        }

        cout << "[Press Enter To Continue]";
        cin.ignore();
        cin.get();


        WebResponse result = binance::placeSpotOrder(API_Key, API_Secret, orderId, exchange, orderSideVar, orderTypeVar, quantity); 

        cout << endl;
        cout << "|| Result: " << endl;
        cout << "| WebResponse success: " << result.success << endl;
        cout << "| WebResponse httpCode: " << result.httpCode << endl;
        cout << "| WebResponse body: " << result.body << endl;
        cout << "| WebResponse errorMsg: " << result.errorMsg << endl;
    } else if (answer == "7") {
        // placeSpotOcoOrder()
        string API_Key, API_Secret, orderId, exchange, orderSide, tpPrice, slPrice, timeInForce;
        double quantity;
        cout << "| Enter API Key: "; cin >> API_Key;
        cout << "| Enter API Secret: "; cin >> API_Secret;
        cout << "| Enter Order ID (e.g. OR_1): "; cin >> orderId;
        cout << "| Enter Exchange (e.g. BTC/USDC): "; cin >> exchange;
        cout << "| Enter Side (Buy/Sell): "; cin >> orderSide;
        cout << "| Enter Quantity (e.g. 1.0): "; cin >> quantity;
        cout << "| Enter TP Price (e.g. 100.0): "; cin >> tpPrice;
        cout << "| Enter SL Price (e.g. 100.0): "; cin >> slPrice;
        cout << "| Enter Time In Force (GTC/IOC/FOK): "; cin >> timeInForce;
        cout << endl;

        binance::Side orderSideVar;
        binance::TimeInForce timeInForceVar;

        if (orderSide == "Buy") {
            orderSideVar = binance::Side::Buy;

        } else if (orderSide == "Sell") {
            orderSideVar = binance::Side::Sell;

        } else {
            cout << "|| Please enter a suitable side." << endl;
            return 1;
        }

        if (timeInForce == "GTC") {
            timeInForceVar = binance::TimeInForce::GTC;

        } else if (timeInForce == "IOC") {
            timeInForceVar = binance::TimeInForce::IOC;

        } else if (timeInForce == "FOK") {
            timeInForceVar = binance::TimeInForce::FOK;
        } else {
            cout << "|| Please enter a suitable timeInForce." << endl;
            return 1;
        }

        cout << "[Press Enter To Continue]";
        cin.ignore();
        cin.get();


        WebResponse result = binance::placeSpotOcoOrder(API_Key, API_Secret, orderId, exchange, orderSideVar, quantity, std::stod(tpPrice), std::stod(slPrice), timeInForceVar); 

        cout << endl;
        cout << "|| Result: " << endl;
        cout << "| WebResponse success: " << result.success << endl;
        cout << "| WebResponse httpCode: " << result.httpCode << endl;
        cout << "| WebResponse body: " << result.body << endl;
        cout << "| WebResponse errorMsg: " << result.errorMsg << endl;
    } else if (answer == "8") {
        // placeFuturesOrder()
        string API_Key, API_Secret, orderId, exchange, orderType, side, positionSide;
        double quantity;
        cout << "| Enter API Key: "; cin >> API_Key;
        cout << "| Enter API Secret: "; cin >> API_Secret;
        cout << "| Enter Order ID (e.g. OR_1): "; cin >> orderId;
        cout << "| Enter Exchange (e.g. BTC/USDC): "; cin >> exchange;
        cout << "| Enter Order Type (e.g Market): "; cin >> orderType;
        cout << "| Enter Side (Buy/Sell): "; cin >> side;
        cout << "| Enter Quantity (e.g. 1.0): "; cin >> quantity;
        cout << "| Enter Position Side (Both/Long/Short): "; cin >> positionSide;
        cout << endl;

        binance::OrderType orderTypeVar;
        binance::Side sideVar;

        if (orderType == "Market") {
            orderTypeVar == binance::OrderType::Market;

        } else if (orderType == "Limit") {
            orderTypeVar == binance::OrderType::Limit;

        } else if (orderType == "Limit_Maker") {
            orderTypeVar == binance::OrderType::Limit_Maker;

        } else if (orderType == "Take_Profit") {
            orderTypeVar == binance::OrderType::Take_Profit;

        } else if (orderType == "Stop_Loss") {
            orderTypeVar == binance::OrderType::Stop_Loss;

        } else if (orderType == "Stop_Loss_Limit") {
            orderTypeVar == binance::OrderType::Stop_Loss_Limit;

        } else {
            cout << "|| Please enter a suitable orderType." << endl;
            return 1;
        }

        if (side == "Buy") {
            sideVar = binance::Side::Buy;

        } else if (side == "Sell") {
            sideVar = binance::Side::Sell;

        }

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
    } else if (answer == "9") {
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
        cout << "| Enter Stop Price (e.g. 100.0): "; cin >> stopPrice;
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
