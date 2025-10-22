#include <iostream>
#include <string>
#include <vector>

#include "order/platform/Binance/binance.hpp"

// -lcurl -lssl -lcrypto -lboost_system

using namespace std;


string GlobalLogFile = "./data/QTrade.log";


int main() {
    writeLogFile({"INFO", "main", "Program started"});
    string market;
    string function;


    cout << "|| Select the Market you want to use:" << endl;
    cout << "| 0) spot" << endl;
    cout << "| 1) futures" << endl;
    cout << endl;
    cout << "> ";
    cin >> market;

    cout << endl << endl;
    if (market == "0" || market == "spot") {
        cout << "|| Select the Spot Function you want to use: " << endl;
        cout << "| 0) getBalance(string API_Key, string API_Secret, string symbol)" << endl;
        cout << "| 1) getMargin(string API_Key, string API_Secret, string symbol, marginKind marginType)" << endl;
        cout << "| 2) getQuantityStepSize(string exchange = \"\")" << endl;
        cout << "| 3) getOpenOrder(string API_Key, string API_Secret, string exchange = \"\")" << endl;
        cout << "| 4) setOrderSettings()" << endl;
        cout << "| 5) placeOrder(string API_key, string API_Secret, string orderId, string exchange, Side orderSide, OrderType orderType, double quantity)" << endl;
        cout << "| 6) setTPOrSL(string API_key, string API_Secret, string orderId, string exchange, Side orderSide, double quantity, double tpPrice, double slPrice, TimeInForce orderTIF = TimeInForce::GTC)" << endl;
        cout << "| 7) cancelOrder()" << endl;
        cout << "| 8) closeOrder()" << endl;

    } else if (market == "1" || market == "futures") {
        cout << "|| Select the Futures Function you want to use: " << endl;

    } else {
        cout << "Please enter an suitable Market name." << endl;
        return 1;
    }
    cout << endl;
    cout << "> ";
    cin >> function;


    cout << "|| All Enum Content" << endl;
    cout << "| MarginKind" << endl;
    cout << "|  Total" << endl;
    cout << "|  Available" << endl;
    cout << "|  Locked" << endl;
    cout << "|" << endl;
    cout << "| Side" << endl;
    cout << "|  Buy" << endl;
    cout << "|  Sell" << endl;
    cout << "| PositionSide" << endl;
    cout << "|  Both" << endl;
    cout << "|  Long" << endl;
    cout << "|  Short" << endl;
    cout << "| OrderType" << endl;
    cout << "|  Market" << endl;
    cout << "|  Limit" << endl;
    cout << "|  Limit_Maker" << endl;
    cout << "|  Take_Profit" << endl;
    cout << "|  Take_Profit_Limit" << endl;
    cout << "|  Stop_Loss" << endl;
    cout << "|  Stop_Loss_Limit" << endl;
    cout << "| TimeInForce" << endl;
    cout << "|  GTC" << endl;
    cout << "|  IOC" << endl;
    cout << "|  FOK" << endl;
    cout << endl << endl;

    if (market == "0" || market == "spot") {
        if (function == "0") {
            // binance::spot::getBalance()
            string API_Key, API_Secret, symbol;
            cout << "| Enter API Key: "; cin >> API_Key;
            cout << "| Enter API Secret: "; cin >> API_Secret;
            cout << "| Enter Symbol (e.g. USDC): "; cin >> symbol;
            cout << endl;

            cout << "[Press Enter To Continue]";
            cin.ignore();
            cin.get();


            cout << endl;
            cout << "|| Result: " << endl;
            cout << "| " << binance::spot::getBalance(API_Key, API_Secret, symbol);
        } else if (function == "1") {
            // binance::spot::getMargin()
            string API_Key, API_Secret, symbol, marginType;
            cout << "| Enter API Key: "; cin >> API_Key;
            cout << "| Enter API Secret: "; cin >> API_Secret;
            cout << "| Enter Symbol (e.g. USDC): "; cin >> symbol;
            cout << "| Enter Margin Type (Total/Available/Locked): "; cin >> marginType;
            cout << endl;

            binance::MarginKind marginTypeVar;

            if (marginType == "Total") {
                marginTypeVar = binance::MarginKind::Total;

            } else if (marginType == "Available") {
                marginTypeVar = binance::MarginKind::Available;

            } else if (marginType == "Locked") {
                marginTypeVar = binance::MarginKind::Locked;

            }

            cout << "[Press Enter To Continue]";
            cin.ignore();
            cin.get();


            cout << endl;
            cout << "|| Result: " << endl;
            cout << "| " << binance::spot::getMargin(API_Key, API_Secret, symbol, marginTypeVar);
        } else if (function == "2") {
            // binance::spot::getQuantityStepSize()
            string exchange;
            cout << "| Enter exchange (e.g. BTC/USDC): "; cin.ignore(); getline(cin, exchange);

            cout << "[Press Enter To Continue]";
            cin.ignore();
            cin.get();


            cout << endl;
            cout << "|| Result: " << endl;
            cout << "| " << binance::spot::getQuantityStepSize(exchange);
        } else if (function == "3") {
            // binance::spot::getOpenOrder()
            string API_Key, API_Secret, exchange;
            cout << "| Enter API Key: "; cin >> API_Key;
            cout << "| Enter API Secret: "; cin >> API_Secret;
            cout << "| Enter Exchange (e.g. BTC/USDC): "; cin.ignore(); getline(cin, exchange);

            cout << "[Press Enter To Continue]";
            cin.ignore();
            cin.get();


            WebResponse result = binance::spot::getOpenOrder(API_Key, API_Secret, exchange);


            cout << endl;
            cout << "|| Result: " << endl;
            cout << "| WebResponse success: " << result.success << endl;
            cout << "| WebResponse httpCode: " << result.httpCode << endl;
            cout << "| WebResponse body: " << result.body << endl;
            cout << "| WebResponse errorMsg: " << result.errorMsg << endl;
        } else if (function == "4") {
            // binance::spot::setOrderSettings()
        } else if (function == "5") {
            // binance::spot::placeOrder()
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


            WebResponse result = binance::spot::placeOrder(API_Key, API_Secret, orderId, exchange, orderSideVar, orderTypeVar, quantity); 


            cout << endl;
            cout << "|| Result: " << endl;
            cout << "| WebResponse success: " << result.success << endl;
            cout << "| WebResponse httpCode: " << result.httpCode << endl;
            cout << "| WebResponse body: " << result.body << endl;
            cout << "| WebResponse errorMsg: " << result.errorMsg << endl;
        } else if (function == "6") {
            // binance::spot::setTPOrSL()
            string API_Key, API_Secret, orderId, exchange, orderType, orderSide, positionSide, timeInForce;
            double quantity, tpPrice, slPrice;
            cout << "| Enter API Key: "; cin >> API_Key;
            cout << "| Enter API Secret: "; cin >> API_Secret;
            cout << "| Enter Order ID (e.g. TP_1-SL_1): "; cin >> orderId;
            cout << "| Enter Exchange (e.g. BTC/USDC): "; cin >> exchange;
            cout << "| Enter Order Type (e.g. TAKE_PROFIT_MARKET-STOP_MARKET): "; cin >> orderType;
            cout << "| Enter Side (BUY/SELL): "; cin >> orderSide;
            cout << "| Enter Quantity (e.g. 1.0): "; cin >> quantity;
            cout << "| Enter Position Side (BOTH/LONG/SHORT): "; cin >> positionSide;
            cout << "| Enter Take Profit Price (e.g. 100.0): "; cin >> tpPrice;
            cout << "| Enter Stop Loss Price (e.g. 100.0): "; cin >> slPrice;
            cout << "| Enter Time In Force (GTC/IOC/FOK): "; cin.ignore(); getline(cin, timeInForce);
            cout << endl;

            binance::Side orderSideVar;
            binance::TimeInForce orderTIFVar;

            if (orderSide == "Buy") {
                orderSideVar = binance::Side::Buy;

            } else if (orderSide == "Sell") {
                orderSideVar = binance::Side::Sell;

            } else {
                cout << "|| Please enter a suitable side." << endl;
                return 1;
            }

            if (timeInForce == "GTC" || timeInForce.empty()) {
                orderTIFVar == binance::TimeInForce::GTC;

            } else if (timeInForce == "IOC") {
                orderTIFVar == binance::TimeInForce::IOC;

            } else if (timeInForce == "FOK") {
                orderTIFVar == binance::TimeInForce::FOK;

            } else {
                cout << "|| Please enter a suitable timeInForce." << endl;
                return 1;
            }

            cout << "[Press Enter To Continue]";
            cin.ignore();
            cin.get();


            WebResponse result = binance::spot::setTPOrSL(API_Key, API_Secret, orderId, exchange, orderSideVar, quantity, tpPrice, slPrice, orderTIFVar);

            cout << endl;
            cout << "|| Result: " << endl;
            cout << "| WebResponse success: " << result.success << endl;
            cout << "| WebResponse httpCode: " << result.httpCode << endl;
            cout << "| WebResponse body: " << result.body << endl;
            cout << "| WebResponse errorMsg: " << result.errorMsg << endl;
        } else if (function == "7") {
            // binance::spot::cancelOrder()
        } else if (function == "8") {
            // binance::spot::closeOrder()
        }
    } else if (market == "0" || market == "futures") {

    } else {
        cout << "Please enter an suitable Market name." << endl;
        return 1;
    }


    writeLogFile({"INFO", "main", "Program ended"});
    return 0;
}