#pragma once
#include <iostream>
#include <vector>
#include <thread>
#include <boost/beast/core.hpp>
#include <boost/beast/websocket.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/strand.hpp>
#include <boost/beast/ssl.hpp>
#include <curl/curl.h>
#include <openssl/hmac.h>
#include <openssl/evp.h>

#define EXTRA_USE_TIME

#include "variable.h"
#include "json.hpp"
#include "ExtraLog.hpp"
#include "extra.hpp"

using json = nlohmann::json;
using tcp = boost::asio::ip::tcp;
namespace beast = boost::beast;  // Boost.Beast
namespace websocket = beast::websocket;
namespace net = boost::asio;  // Boost.Asio

// -lcurl -lssl -lcrypto -lboost_system


extern ExtraLog NetworkLog;

struct WebResponse {
    bool success = false;
    int64_t httpCode = 0;
    std::string body = "";
    std::string errorMsg = "";
};


// cURL callback
size_t WriteCallback(void* contents, size_t size, size_t nmemb, std::string* output) {
    try {
        output->append((char*)contents, size * nmemb);
    } catch (...) {
        return 0;  // Error
    }


    return size * nmemb;
}

std::string hmac_sha256(const std::string& key, const std::string& data) {
    unsigned char* digest;
    digest = HMAC(EVP_sha256(), key.c_str(), key.length(), (unsigned char*)data.c_str(), data.length(), NULL, NULL);

    std::ostringstream oss;
    for (int i = 0; i < 32; i++) {
        oss << std::hex << std::setw(2) << std::setfill('0') << (int)digest[i];
    }
    return oss.str();
}


std::vector<Candle> getChartData(const std::string& apiAddr) {
    // Input Check
    if (apiAddr.empty()) {
        NetworkLog.write({"WARNING", "NETWORK getChartData", "\"apiAddr\" is empty"});
        return {};
    }


    std::vector<Candle> returnData;
    std::string readBuffer;

    // CURL
    {
        CURL* curl = curl_easy_init();
        if (!curl) {
            NetworkLog.write({"WARNING", "NETWORK getChartData", "CURL init error"});
            return returnData;
        }


        curl_easy_setopt(curl, CURLOPT_URL, apiAddr.c_str());
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);

        curl_easy_setopt(curl, CURLOPT_USERAGENT, "QTrade-network/getChartData");  // User Agent
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);  // 10 second Request Timeout

        CURLcode res = curl_easy_perform(curl);


        // Check Output
        if (res != CURLE_OK) {
            NetworkLog.write({"WARNING", "NETWORK getChartData", curl_easy_strerror(res)});
            std::cerr << "cURL Error: " << curl_easy_strerror(res) << std::endl;
            return returnData;
        }

        if (readBuffer.empty()) {
            NetworkLog.write({"WARNING", "NETWORK getChartData", "readBuffer is Empty, could not get Data"});
            return returnData;
        }


        curl_easy_cleanup(curl);
    }


    try {
        json j = json::parse(readBuffer);

        // Check Json Data
        if (j.empty()) {
            NetworkLog.write({"WARNING", "NETWORK getChartData", "Could not start json Parse"});
            return returnData;
        };

        if (!j.is_array()) {
            NetworkLog.write({"WARNING", "NETWORK getChartData", "Json Parse is not Array"});
            return returnData;
        }


        for (size_t i = 0; i < j.size(); i++) {
            const auto& item = j[i];
            Candle c;
            c.index      = i;
            c.open_time  = item[0].get<int64_t>();
            c.open       = std::stod(item[1].get<std::string>());
            c.high       = std::stod(item[2].get<std::string>());
            c.low        = std::stod(item[3].get<std::string>());
            c.close      = std::stod(item[4].get<std::string>());
            c.close_time = item[6].get<int64_t>();
            returnData.push_back(c);
        }
    } catch (const std::exception& e) {
        std::cerr << "JSON parse error: " << e.what() << std::endl;
        NetworkLog.write({"WARNING", "NETWORK getChartData", e.what()});
        return returnData;
    }


    // Check Output
    if (returnData.empty()) {
        NetworkLog.write({"WARNING", "NETWORK getChartData", "Connot transfer Data to Json"});
        return returnData;
    }


    NetworkLog.write({"INFO", "NETWORK getChartData", "getChartData used"});
    return returnData;
}

std::vector<Candle> getUnlimitedChartData(std::string exchange, const std::string timeframe, const std::string time) {
    // Input Check
    if (exchange.empty() || timeframe.empty() || time.empty()) {
        NetworkLog.write({"WARNING", "NETWORK getUnlimitedChartData", "\"symbol\" or \"timeframe\" or \"time\" is empty"});
        return {};
    }

    if (exchange.find("/") != std::string::npos) {
        exchange.erase(exchange.find("/"), 1);
    }


    std::vector<Candle> returnData;
    int64_t startTime;
    int64_t endTime;

    // Find startTime
    {
        std::vector<Candle> tempData;


        const std::string url = "https://api.binance.com/api/v3/klines?symbol=" + exchange + "&interval=" + timeframe + "&limit=" + "1";
        tempData = getChartData(url);

        if (tempData.empty()) {
            return returnData;
        }


        endTime = tempData.back().close_time;
        startTime = endTime - (timeToSec(time) * 1000);
    }


    while (startTime < endTime) {
        std::vector<Candle> tempData;
        const std::string url = "https://api.binance.com/api/v3/klines?symbol=" + exchange + "&interval=" + timeframe + "&startTime=" + std::to_string(startTime) + "&limit=" + "1000";


        // Check Data and Fix new Data Index
        tempData = getChartData(url);
        if (tempData.empty()) {
            break;
        }

        for (auto& c : tempData) {
            c.index = returnData.size();
            returnData.push_back(c);
        }

        // Check is The last data
        //if (tempData.size() < 1000) {
        //    break;
        //}


        startTime = returnData.back().close_time + 1;
        std::this_thread::sleep_for(std::chrono::milliseconds(250));  // Rate limit
    }


    NetworkLog.write({"INFO", "NETWORK getUnlimitedChartData", "getUnlimitedData used"});
    return returnData;
}

void conncetWebsocket(std::vector<Candle>& chartData, const std::string host, const std::string port, const std::string target, const std::string& apiAddr, int& networkErrorCount, bool getOpenCandle = true) {
    NetworkLog.write({"INFO", "NETWORK conncetWebsocket", "conncetWebsocket used"});
    bool pingDoOnce = false;


    while (true) {
        try {
            net::io_context ioc;
            tcp::resolver resolver(ioc);
            net::ssl::context ctx(net::ssl::context::sslv23_client);
            websocket::stream<beast::ssl_stream<tcp::socket>> ws(ioc, ctx);


            // DNS
            auto const results = resolver.resolve(host, port);

            // Connect TCP
            net::connect(ws.next_layer().next_layer(), results.begin(), results.end());

            // TLS Handshake
            ws.next_layer().handshake(net::ssl::stream_base::client);

            // SNI (Server Name Indication)
            if (!SSL_set_tlsext_host_name(ws.next_layer().native_handle(), host.c_str())) {
                beast::error_code ec{static_cast<int>(::ERR_get_error()), net::error::get_ssl_category()};
                throw beast::system_error{ec};
            }

            // Handshake
            ws.handshake(host, target);

            if (chartData.empty()){
                chartData = getChartData(apiAddr);
                NetworkLog.write({"INFO", "NETWORK conncetWebsocket", "getData was executed by conncetWebsocket"});

                if (chartData.empty()) {
                    NetworkLog.write({"WARNING", "NETWORK conncetWebsocket", "Connot get chartData by getData"});
                    return;
                }
            }


            // Ping Pong
            if (!pingDoOnce) {
                pingDoOnce = true;
                std::thread([&ws]() {
                    while (true) {
                        try {
                            ws.ping({});
                            std::this_thread::sleep_for(std::chrono::seconds(60));
                        } catch (...) {
                            NetworkLog.write({"INFO", "NETWORK conncetWebsocket", "Could not send a Ping to the server"});
                            std::cerr << "Ping failed." << std::endl;
                            break;
                        }
                    }
                }).detach();
            }


            // Read Loop
            while (true) {
                beast::flat_buffer buffer;
                ws.read(buffer);


                try {
                    auto parsed = json::parse(beast::buffers_to_string(buffer.data()));


                    if (parsed.contains("k")) {
                        const auto& kline = parsed["k"];

                        // Get Open Candle Check
                        if (!getOpenCandle) {
                            // If Candle status is not Closed
                            if (kline["x"] == false) {
                                continue;
                            }
                        }


                        if (!chartData.empty() && kline["t"] == chartData.back().open_time) {
                            // Last Candel not Closed
                            Candle c;
                            c.index = chartData.back().index;
                            c.open_time  = kline["t"].get<long>();
                            c.open       = std::stod(kline["o"].get<std::string>());
                            c.high       = std::stod(kline["h"].get<std::string>());
                            c.low        = std::stod(kline["l"].get<std::string>());
                            c.close      = std::stod(kline["c"].get<std::string>());
                            c.close_time = kline["T"].get<long>();
                            chartData.back() = c;

                        } else {
                            // Last Candle Closed (Create a New Candle)
                            Candle c;
                            c.index = chartData.back().index + 1;
                            c.open_time  = kline["t"].get<long>();
                            c.open       = std::stod(kline["o"].get<std::string>());
                            c.high       = std::stod(kline["h"].get<std::string>());
                            c.low        = std::stod(kline["l"].get<std::string>());
                            c.close      = std::stod(kline["c"].get<std::string>());
                            c.close_time = kline["T"].get<long>();
                            chartData.push_back(c);

                        }
                    }
                } catch(const std::exception& e) {
                    NetworkLog.write({"WARNING", "NETWORK conncetWebsocket", e.what()});
                    std::cerr << "JSON parse error: " << e.what() << std::endl;

                }
            }
        } catch(const std::exception& e) {
            std::cerr << "WebSocket Error(connectWebsocket): " << e.what() << std::endl;
            std::cerr << "WebSocket will be reconnected in 10 seconds." << std::endl;
            NetworkLog.write({"WARNING", "NETWORK conncetWebsocket", e.what()});
            NetworkLog.write({"INFO", "NETWORK conncetWebsocket", "WebSocket will be reconnected in 10 seconds"});
            chartData.clear();
            networkErrorCount++;
            std::this_thread::sleep_for(std::chrono::seconds(10));

        }
    }
}


WebResponse sendRequest(const std::string& httpMethod, const std::string& endpoint, const std::string& query = "", const std::string body = "") {
    NetworkLog.write({"INFO", "NETWORK sendRequest", "sendRequest used"});
    WebResponse response;
    std::string fullUrl = endpoint;
    
    if (!query.empty()) {
        fullUrl += "?" + query;
    }


    // CURL
    {
        CURL* curl = curl_easy_init();
        if (!curl) {
            NetworkLog.write({"WARNING", "NETWORK sendRequest", "CURL init error"});

            response.success = false;
            return response;
        };


        curl_easy_setopt(curl, CURLOPT_URL, fullUrl.c_str());
        if (httpMethod == "GET") {
            // GET Method

        } else if (httpMethod == "POST") {
            // POST Method
            curl_easy_setopt(curl, CURLOPT_POST, 1L);
            curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());

        } else {
            // CUSTOM Method
            curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, httpMethod.c_str());

        }
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response.body);

        curl_easy_setopt(curl, CURLOPT_USERAGENT, "QTrade-network/sendRequest");  // User Agent
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);  // 10 second Request Timeout
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);

        CURLcode res = curl_easy_perform(curl);

        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &response.httpCode);

        curl_easy_cleanup(curl);


        response.success = (response.httpCode >= 200 && response.httpCode < 300);
    };


    return response;
}

WebResponse sendSignedRequest(const std::string& httpMethod, const std::string& apiKey, const std::string& endpoint, const std::string& query, const std::string& signature, const std::string body = "") {
    NetworkLog.write({"INFO", "NETWORK sendSignedRequest", "sendSignedRequest used"});
    WebResponse response;
    std::string fullUrl = endpoint;

    if (!query.empty()) {
        fullUrl += "?" + query + "&signature=" + signature;

    } else {
        fullUrl +=  "?signature=" + signature;

    }


    // CURL
    {
        CURL* curl = curl_easy_init();
        if (!curl) {
            NetworkLog.write({"WARNING", "NETWORK sendSignedRequest", "CURL init error"});

            response.success = false;
            return response;
        };


        struct curl_slist* headers = nullptr;
        const std::string headerKey = "X-MBX-APIKEY: " + apiKey;
        headers = curl_slist_append(headers, headerKey.c_str());

        curl_easy_setopt(curl, CURLOPT_URL, fullUrl.c_str());
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        if (httpMethod == "GET") {
            // GET Method

        } else if (httpMethod == "POST") {
            // POST Method
            curl_easy_setopt(curl, CURLOPT_POST, 1L);
            curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());

        } else {
            // CUSTOM Method
            curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, httpMethod.c_str());

        }
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response.body);

        curl_easy_setopt(curl, CURLOPT_USERAGENT, "QTrade-network/sendSignedRequest");  // User Agent
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);  // 10 second Request Timeout
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);

        CURLcode res = curl_easy_perform(curl);

        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &response.httpCode);

        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);


        response.success = (response.httpCode >= 200 && response.httpCode < 300);
    };


    return response;
}
