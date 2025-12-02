#include <iostream>
#include <iomanip>
#include <thread>
#include <ctime>
#include <string>

#include "ASCIIColors.hpp"
#include "order/broker/Binance/binance.hpp"


using namespace std;


ExtraLog NetworkLog("./data/Binance.log", {"immediately"});
ExtraLog ExtraHppLog("./data/Binance.log", {"immediately"});
ExtraLog BinanceLog("./data/Binance.log", {"immediately"});


int main() {
    string answer;
    cout << "|| Please enter Symbol" << endl;
    cout << "> ";
    cin >> answer;

    const string symbol = answer;


    cout << endl;
    cout << "|| Please enter API Key" << endl;
    cout << "> ";
    cin >> answer;

    const string API_Key = answer;


    cout << endl;
    cout << "|| Please enter API Secret" << endl;
    cout << "> ";
    cin >> answer;

    const string API_Secret = answer;
    answer.clear();


    cout << clearScreen();


    double balance = 0.0;
    double oldBalance = balance;
    while (true) {
        balance = binance::spot::getBalance(API_Key, API_Secret, symbol);

        if (balance != -1.0) {
            if (balance != oldBalance) {
                time_t localTime = time(nullptr);
                cout << "| Balance: " << balance << " / " << put_time(localtime(&localTime), "%Y-%m-%d %H:%M:%S") <<  endl;


                oldBalance = balance;
            }
        } else {
            oldBalance = balance;
            cout << "|| binance::spot::getBalance error, please check the logs." << endl;
        }



        this_thread::sleep_for(chrono::seconds(30));
    }


    
}