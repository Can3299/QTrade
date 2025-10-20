#include <iostream>
#include <string>
#include <thread>

#include "network.hpp"

// -lcurl -lssl -lcrypto -lboost_system

using namespace std;


string GlobalLogFile = "./data/QTrade.log";


int main() {
    writeLogFile({"INFO", "main", "Program started"});
    string answer;


    cout << "|| Please select the name of the function you want to run:" << endl;
    cout << "| 0) hmac_sha256" << endl;
    cout << "| 1) getChartData" << endl;
    cout << "| 2) getUnlimitedChartData" << endl;
    cout << "| 3) conncetWebsocket" << endl;
    cout << "| 4) sendSignedPostRequest" << endl;
    cout << "> ";
    cin >> answer;


    cout << endl;
    if (answer == "0" || answer == "hmac_sha256") {
        string key, data;
        cout << "| Enter key: "; cin >> key;
        cout << "| Enter data: "; cin >> data;

        cout << "[Press Enter To Continue]";
        cin.ignore();
        cin.get();


        cout << endl;
        cout << "|| Result: " << endl;
        cout << "| " << hmac_sha256(key, data);
    } else if (answer == "1" || answer == "getChartData") {
        string apiAddr;
        cout << "| Enter apiAddr: "; cin >> apiAddr;

        cout << "[Press Enter To Continue]";
        cin.ignore();
        cin.get();


        cout << endl;
        cout << "|| Result: " << endl;
        cout << "| <index>  <open_time> <open> <high> <low> <close> <close_time>" << endl;
        for (const auto& c : getChartData(apiAddr)) {
            cout << "| " << c.index << "  " << c.open_time << " " << c.open << " " << c.high << " " << c.low << " " << c.close << " " << c.close_time << endl;
        }
    } else if (answer == "2" || answer == "getUnlimitedChartData") {
        string time, exchange, timeframe;
        cout << "| Enter Exchange: "; cin >> exchange;
        cout << "| Enter timeframe: "; cin >> timeframe;
        cout << "| Enter time: "; cin >> time;

        cout << "[Press Enter To Continue]";
        cin.ignore();
        cin.get();


        cout << endl;
        cout << "|| Result: " << endl;
        cout << "| <index>  <open_time> <open> <high> <low> <close> <close_time>" << endl;
        for (const auto& c : getUnlimitedChartData(exchange, timeframe, time)) {
            cout << "| " << c.index << "  " << c.open_time << " " << c.open << " " << c.high << " " << c.low << " " << c.close << " " << c.close_time << endl;
        }
    } else if (answer == "3" || answer == "conncetWebsocket") {
        vector<Candle> chartData;
        string host, port, target, apiAddr;
        int networkErrorCount = 0;
        bool getOpenCandle = true;
        cout << "| Enter host: "; cin >> host;
        cout << "| Enter port: "; cin >> port;
        cout << "| Enter target: "; cin >> target;
        cout << "| Enter apiAddr: "; cin >> apiAddr;
        cout << "| Enter getOpenCandle(1=True / 0=False): "; cin >> getOpenCandle;

        cout << "[Press Enter To Continue]";
        cin.ignore();
        cin.get();


        thread tWebsocket(conncetWebsocket, ref(chartData), host, port, target, ref(apiAddr), ref(networkErrorCount), getOpenCandle);
        tWebsocket.detach();

        cout << endl;
        cout << "|| Threada detached" << endl;
        cout << "|| Result: " << endl;
        cout << "| <index>  <open_time> <open> <high> <low> <close> <close_time>" << endl;

        int oldCandleDataSize = chartData.size();
        while (true) {
            if (oldCandleDataSize != chartData.size()) {
                for (size_t i = oldCandleDataSize; i < chartData.size(); i++) {
                    Candle c = chartData.at(i);
                    cout << "| " << c.index << "  " << c.open_time << " " << c.open << " " << c.high << " " << c.low << " " << c.close << " " << c.close_time << endl;
                    
                }


                oldCandleDataSize = chartData.size();
                this_thread::sleep_for(chrono::seconds(10));
            }
        }
    } else if (answer == "4" || answer == "sendSignedPostRequest") {
        string httpMethod, apiKey, endpoint, query, signature, body;
        cout << "| Enter httpMethod: "; cin >> httpMethod;
        cout << "| Enter apiKey: "; cin >> apiKey;
        cout << "| Enter endpoint: "; cin >> endpoint;
        cout << "| Enter query: "; cin >> query;
        cout << "| Enter signature: "; cin >> signature;
        cout << "| Enter body: "; cin.ignore(); getline(cin, body);

        cout << "[Press Enter To Continue]";
        cin.ignore();
        cin.get();


        WebResponse result = sendSignedRequest(apiKey, endpoint, query, signature, body);

        cout << endl;
        cout << "|| Result: " << endl;
        cout << "| WebResponse success: " << result.success << endl;
        cout << "| WebResponse httpCode: " << result.httpCode << endl;
        cout << "| WebResponse body: " << result.body << endl;
        cout << "| WebResponse errorMsg: " << result.errorMsg << endl;
    } else {
        cout << "Invalid option." << endl;
        return 1;
    }


    writeLogFile({"INFO", "main", "Program ended"});
    return 0;
}