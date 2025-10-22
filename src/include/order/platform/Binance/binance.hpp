#pragma once
#include <string>
#include <vector>

#include "network.hpp"
#include "ExtraLog.hpp"
#include "order/platform/platform.h"


// Binance / https://www.binance.com/en/binance-api


namespace binance {
    inline constexpr const char* name = "Binance";
    inline constexpr const char* developer = "QTrade";
    inline constexpr const char* version = "1.0.0";
    inline constexpr const char* lastUpdateTime = "2025-10-08";


    enum MarginKind {Total ,Available, Locked};

    enum Side {Buy, Sell};  // https://developers.binance.com/docs/binance-spot-api-docs/enums#side
    enum PositionSide {Both, Long, Short};  // https://developers.binance.com/docs/derivatives/usds-margined-futures/trade/rest-api#request-parameters
    enum OrderType {Market, Limit, Limit_Maker, Take_Profit, Take_Profit_Limit, Stop_Loss, Stop_Loss_Limit};  // https://developers.binance.com/docs/binance-spot-api-docs/enums#order-types-ordertypes-type
    enum TimeInForce {GTC, IOC, FOK};  // https://developers.binance.com/docs/binance-spot-api-docs/enums#time-in-force-timeinforce


    WebResponse checkResponse (const WebResponse& response) {
        WebResponse result = response;

        if (!result.body.empty()) {
            try {
                json status = json::parse(result.body);

                if (!status.contains("code") || !status.contains("msg") || status.contains("orderId")) {
                    result.success = true;
                }
            } catch(const json::parse_error& e) {
                result.success = false;
            }

            // If Result is HTML Page
            if (result.body.find("<html>") != std::string::npos && result.body.find("</html>") != std::string::npos) {
                result.success = false;
            }
        }

        if (result.body.empty() || !result.errorMsg.empty()) {
            result.success = false;
        }


        return result;
    }



    namespace spot {
        // https://developers.binance.com/docs/binance-spot-api-docs/rest-api/account-endpoints
        double getBalance(const std::string& API_Key, const std::string& API_Secret, const std::string& symbol) {
            // Spot
            std::string sBaseUrl = "https://api.binance.com";
            std::string sEndPoint = "/api/v3/account";


            WebResponse response;
            double balance = 0.0;
            long timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
            std::string query = "timestamp=" + std::to_string(timestamp);

            std::string signature = hmac_sha256(API_Secret, query);

            response = sendSignedRequest("GET", API_Key, sBaseUrl + sEndPoint, query, signature);


            // Check Response
            response = checkResponse(response);


            if (response.success) {
                writeLogFile({"INFO", "BINANCE getBalance", "The balance was successfully received"});
                json jBalance = json::parse(response.body);

                if (jBalance.contains("balances")) {
                    for (const auto& assets : jBalance["balances"]) {
                        if (assets["asset"] == symbol) {
                            balance = std::stod(assets["free"].get<std::string>());
                            balance += std::stod(assets["locked"].get<std::string>());
                        }
                    }
                }
            } else {
                writeLogFile({"WARNING", "BINANCE getBalance", "Some issues were found in \"response\" | ErrorMSG: " + response.errorMsg + " Body: " + response.body});
            }


            return balance;
        }

        // https://developers.binance.com/docs/binance-spot-api-docs/rest-api/account-endpoints
        double getMargin(const std::string& API_Key, const std::string& API_Secret, const std::string& symbol, const MarginKind& marginType) {
            // Spot
            std::string sBaseUrl = "https://api.binance.com";
            std::string sEndPoint = "/api/v3/account";


            WebResponse response;
            double margin = 0.0;
            long timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
            std::string query = "timestamp=" + std::to_string(timestamp);

            std::string signature = hmac_sha256(API_Secret, query);

            response = sendSignedRequest("GET", API_Key, sBaseUrl + sEndPoint, query, signature);


            // Check Response
            response = checkResponse(response);

            if (response.success) {
                writeLogFile({"INFO", "BINANCE getBalance", "The balance was successfully received"});
                json jBalance = json::parse(response.body);

                if (jBalance.contains("balances")) {
                    for (const auto& assets : jBalance["balances"]) {
                        if (assets["asset"] == symbol) {
                            if (marginType == MarginKind::Total) {
                                margin = std::stod(assets["free"].get<std::string>());
                                margin += std::stod(assets["locked"].get<std::string>());

                            } else if (marginType == MarginKind::Available) {
                                margin = std::stod(assets["free"].get<std::string>());

                            } else if (marginType == MarginKind::Locked) {
                                margin += std::stod(assets["locked"].get<std::string>());

                            }
                        }
                    }
                }
            } else {
                writeLogFile({"WARNING", "BINANCE getBalance", "Some issues were found in \"response\" | ErrorMSG: " + response.errorMsg + " Body: " + response.body});
            }


            return margin;
        }

        double getQuantityStepSize(std::string exchange = "") {
            // Spot
            std::string sBaseUrl = "https://api.binance.com";
            std::string sEndPoint = "/api/v3/exchangeInfo";

            if (exchange.find("/") != std::string::npos) {
                exchange.erase(exchange.find("/"), 1);
            }

            WebResponse response;
            double stepSize = -1.0;
            std::string query;
            
            if (!exchange.empty()) {
                query = "symbol=" + exchange;
            }


            response = sendRequest("GET", sBaseUrl + sEndPoint, query);


            // Check Response
            response = checkResponse(response);
            if (!response.success) {
                writeLogFile({"WARNING", "BINANCE getOpenOrder", "Some issues were found in \"response\" | ErrorMSG: " + response.errorMsg + " Body: " + response.body});
            }

            if (response.success) {
                try {
                    json j = json::parse(response.body);

                    if (j.contains("symbols") && j["symbols"].is_array() && !j["symbols"].empty()) {
                        for (const auto& c : j["symbols"]) {
                            if (c["symbol"] == exchange && c.contains("filters")) {
                                for (const auto& x : c["filters"]) {
                                    // For Limit Orders
                                    if (x["filterType"] == "LOT_SIZE" && x.contains("stepSize")) {
                                        stepSize = std::stod(x["stepSize"].get<std::string>());
                                        break;

                                    }

                                    // For Market Orders
                                    //if (x["filterType"] == "MARKET_LOT_SIZE" && x.contains("stepSize")) {
                                    //    stepSize = std::stod(x["stepSize"].get<std::string>());
                                    //    break;
                                    //}
                                }
                            }
                        }
                    }
                } catch(const std::exception& e) {
                    writeLogFile({"WARNING", "BINANCE getQuantityStepSize", "Json parse failure"});
                    return stepSize;
                }
                

            }

            // When not changed
            if (stepSize == -1.0) {
                writeLogFile({"WARNING", "BINANCE getQuantityStepSize", "Could not get Step Size"});
                return stepSize;
            } else {
                writeLogFile({"INFO", "BINANCE getQuantityStepSize", "The Step Size was successfully Founded."});
            }


            return stepSize;
        }

        // https://developers.binance.com/docs/binance-spot-api-docs/rest-api/account-endpoints
        WebResponse getOpenOrder(const std::string& API_Key, const std::string& API_Secret, std::string exchange = "") {
            // Spot
            std::string sBaseUrl = "https://api.binance.com";
            std::string sEndPoint = "/api/v3/openOrders";

            if (exchange.find("/") != std::string::npos) {
                exchange.erase(exchange.find("/"), 1);
            }

            WebResponse response;
            long timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
            std::string query = "&symbol=" + exchange +
                "&timestamp="+ std::to_string(timestamp);

            const std::string signature = hmac_sha256(API_Secret, query);


            response = sendSignedRequest("GET", API_Key, sBaseUrl + sEndPoint, query, signature);


            // Check Response
            response = checkResponse(response);
            if (!response.success) {
                writeLogFile({"WARNING", "BINANCE getOpenOrder", "Some issues were found in \"response\" | ErrorMSG: " + response.errorMsg + " Body: " + response.body});
            }

            return response;
        }


        std::vector<WebResponse> setOrderSettings() {
            writeLogFile({"ERROR", "BINANCE setOrderSettings", "setOrderSettings function is unavailable."});
            exit(1);
        }

        // https://developers.binance.com/docs/binance-spot-api-docs/rest-api/trading-endpoints
        WebResponse placeOrder(const std::string& API_key, const std::string& API_Secret, const std::string& orderId, std::string exchange, const Side& orderSide, const OrderType& orderType, const double& quantity) {
            writeLogFile({"INFO", "BINANCE placeOrder", "placeOrder used"});
            // Spot
            std::string sBaseUrl = "https://api.binance.com";
            std::string sEndPoint = "/api/v3/order";

            if (exchange.find("/") != std::string::npos) {
                exchange.erase(exchange.find("/"), 1);
            }


            WebResponse response;
            long timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
            std::string query = "newClientOrderId=" + orderId + 
                "&symbol=" + exchange + 
                "&side=";
                switch (orderSide) {
                    case Side::Buy:
                        query += "BUY";
                        break;
                    case Side::Sell:
                        query += "SELL";
                        break;
                    default: 
                        return response;
                }
            query += "&type=";
                switch (orderType) {
                    case OrderType::Market:
                        query += "MARKET";
                        break;
                    case OrderType::Limit:
                        query += "LIMIT";
                        break;
                    case OrderType::Limit_Maker:
                        query += "LIMIT_MAKER";
                        break;
                    case OrderType::Take_Profit:
                        query += "TAKE_PROFIT";
                        break;
                    case OrderType::Take_Profit_Limit:
                        query += "TAKE_PROFIT_LIMIT";
                        break;
                    case OrderType::Stop_Loss:
                        query += "STOP_LOSS";
                        break;
                    case OrderType::Stop_Loss_Limit:
                        query += "STOP_LOSS_LIMIT";
                        break;
                    default:
                        return response;
                } 
            query += "&quantity=" + std::to_string(quantity) + 
                "&timestamp=" + std::to_string(timestamp);

            const std::string signature = hmac_sha256(API_Secret, query);


            response = sendSignedRequest("POST", API_key, sBaseUrl + sEndPoint, query, signature);


            // Check Response
            response = checkResponse(response);
            if (!response.success) {
                writeLogFile({"WARNING", "BINANCE placeOrder", "Some issues were found in \"response\" | ErrorMSG: " + response.errorMsg + " Body: " + response.body});
            }

            return response;
        }

        // https://developers.binance.com/docs/binance-spot-api-docs/rest-api/trading-endpoints#new-oco---deprecated-trade
        WebResponse setTPOrSL(const std::string& API_key, const std::string& API_Secret, const std::string& orderId, std::string exchange, const Side& orderSide,  const double& quantity, const double& tpPrice, const double& slPrice, const TimeInForce& orderTIF = TimeInForce::GTC) {
            writeLogFile({"INFO", "BINANCE setTPOrSL", "setTPOrSL used"});
            // Spot
            std::string sBaseUrl = "https://api.binance.com";
            std::string sEndPoint = "/api/v3/order/oco";

            if (exchange.find("/") != std::string::npos) {
                exchange.erase(exchange.find("/"), 1);
            }


            WebResponse response;
            long timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
            std::string query = "listClientOrderId=" + orderId + 
                "&symbol=" + exchange + 
                "&side=";
                switch (orderSide) {
                    case Side::Buy:
                        query += "SELL";
                        break;
                    case Side::Sell:
                        query += "BUY";
                        break;
                    default: 
                        return response;
                }
            query += "&quantity=" + std::to_string(quantity) + 
                "&price=" + std::to_string(tpPrice) +
                "&stopPrice=" + std::to_string(slPrice) +
                "&stopLimitPrice=" + std::to_string(slPrice) +
                "&stopLimitTimeInForce=";
                switch (orderTIF) {
                    case TimeInForce::GTC:
                        query += "GTC";
                        break;
                    case TimeInForce::IOC:
                        query += "IOC";
                        break;
                    case TimeInForce::FOK:
                        query += "FOK";
                        break;
                    default:
                        return response;
                }
            query += "&timestamp=" + std::to_string(timestamp);

            const std::string signature = hmac_sha256(API_Secret, query);


            response = sendSignedRequest("POST", API_key, sBaseUrl + sEndPoint, query, signature);


            // Check Response
            response = checkResponse(response);
            if (!response.success) {
                writeLogFile({"WARNING", "BINANCE setTPOrSL", "Some issues were found in \"response\" | ErrorMSG: " + response.errorMsg + " Body: " + response.body});
            }

            return response;
        }

        WebResponse cancelOrder() {

        }

        void closeOrder() {

        }
    }



    namespace futures {
        double getBalance(const std::string& API_Key, const std::string& API_Secret, const std::string& symbol) {
            // Futures
            std::string fBaseUrl = "https://fapi.binance.com";
            std::string fEndPoint = "/fapi/v3/account";


            WebResponse response;
            double balance = 0.0;
            long timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
            std::string query = "timestamp=" + std::to_string(timestamp);

            std::string signature = hmac_sha256(API_Secret, query);

            response = sendSignedRequest("GET", API_Key, fBaseUrl + fEndPoint, query, signature);


            // Check Response
            response = checkResponse(response);


            if (response.success) {
                writeLogFile({"INFO", "BINANCE getBalance", "The balance was successfully received"});
                json jBalance = json::parse(response.body);

                if (jBalance.contains("assets")) {
                    for (const auto& assets : jBalance["assets"]) {
                        if (assets["asset"] == symbol) {
                            balance = std::stod(assets["walletBalance"].get<std::string>());
                        }
                    }
                }
            } else {
                writeLogFile({"WARNING", "BINANCE getBalance", "Some issues were found in \"response\" | ErrorMSG: " + response.errorMsg + " Body: " + response.body});
            }


            return balance;
        }

        double getMargin(const std::string& API_Key, const std::string& API_Secret, const std::string& symbol, const MarginKind& marginType) {
            // Futures
            std::string fBaseUrl = "https://fapi.binance.com";
            std::string fEndPoint = "/fapi/v3/account";


            WebResponse response;
            double margin = 0.0;
            long timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
            std::string query = "timestamp=" + std::to_string(timestamp);

            std::string signature = hmac_sha256(API_Secret, query);

            response = sendSignedRequest("GET", API_Key, fBaseUrl + fEndPoint, query, signature);


            // Check Response
            response = checkResponse(response);

            if (response.success) {
                writeLogFile({"INFO", "BINANCE getBalance", "The balance was successfully received"});
                json jBalance = json::parse(response.body);

                if (jBalance.contains("assets")) {
                    for (const auto& assets : jBalance["assets"]) {
                        if (assets["asset"] == symbol) {
                            if (marginType == MarginKind::Total) {
                                margin = std::stod(assets["walletBalance"].get<std::string>());

                            } else if (marginType == MarginKind::Available) {
                                margin = std::stod(assets["availableBalance"].get<std::string>());

                            } else if (marginType == MarginKind::Locked) {
                                margin = std::stod(assets["initialMargin"].get<std::string>());

                            }
                        }
                    }
                }
            } else {
                writeLogFile({"WARNING", "BINANCE getBalance", "Some issues were found in \"response\" | ErrorMSG: " + response.errorMsg + " Body: " + response.body});
            }


            return margin;
        }

        // https://fapi.binance.com/fapi/v1/exchangeInfo
        double getQuantityStepSize(std::string exchange = "") {
            // Futures
            std::string fBaseUrl = "https://fapi.binance.com";
            std::string fEndPoint = "/fapi/v3/exchangeInfo";

            if (exchange.find("/") != std::string::npos) {
                exchange.erase(exchange.find("/"), 1);
            }

            WebResponse response;
            double stepSize = -1.0;
            std::string query;
            
            if (!exchange.empty()) {
                query = "symbol=" + exchange;
            }


            response = sendRequest("GET", fBaseUrl + fEndPoint, query);


            // Check Response
            response = checkResponse(response);
            if (!response.success) {
                writeLogFile({"WARNING", "BINANCE getOpenOrder", "Some issues were found in \"response\" | ErrorMSG: " + response.errorMsg + " Body: " + response.body});
            }

            if (response.success) {
                try {
                    json j = json::parse(response.body);

                    if (j.contains("symbols") && j["symbols"].is_array() && !j["symbols"].empty()) {
                        for (const auto& c : j["symbols"]) {
                            if (c["symbol"] == exchange && c.contains("filters")) {
                                for (const auto& x : c["filters"]) {
                                    // For Limit Orders
                                    if (x["filterType"] == "LOT_SIZE" && x.contains("stepSize")) {
                                        stepSize = std::stod(x["stepSize"].get<std::string>());
                                        break;

                                    }

                                    // For Market Orders
                                    //if (x["filterType"] == "MARKET_LOT_SIZE" && x.contains("stepSize")) {
                                    //    stepSize = std::stod(x["stepSize"].get<std::string>());
                                    //    break;
                                    //}
                                }
                            }
                        }
                    }
                } catch(const std::exception& e) {
                    writeLogFile({"WARNING", "BINANCE getQuantityStepSize", "Json parse failure"});
                    return stepSize;
                }
                

            }

            // When not changed
            if (stepSize == -1.0) {
                writeLogFile({"WARNING", "BINANCE getQuantityStepSize", "Could not get Step Size"});
                return stepSize;
            } else {
                writeLogFile({"INFO", "BINANCE getQuantityStepSize", "The Step Size was successfully Founded."});
            }


            return stepSize;
        }

        // https://developers.binance.com/docs/derivatives/usds-margined-futures/trade/rest-api/Current-All-Open-Orders
        WebResponse getOpenOrder(const std::string& API_Key, const std::string& API_Secret, std::string exchange = "") {
            // Futures
            std::string fBaseUrl = "https://fapi.binance.com";
            std::string fEndPoint = "/fapi/v1/openOrders";

            if (exchange.find("/") != std::string::npos) {
                exchange.erase(exchange.find("/"), 1);
            }

            WebResponse response;
            long timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
            std::string query = "&symbol=" + exchange +
                "&timestamp="+ std::to_string(timestamp);

            const std::string signature = hmac_sha256(API_Secret, query);


            response = sendSignedRequest("GET", API_Key, fBaseUrl + fEndPoint, query, signature);


            // Check Response
            response = checkResponse(response);
            if (!response.success) {
                writeLogFile({"WARNING", "BINANCE getOpenOrder", "Some issues were found in \"response\" | ErrorMSG: " + response.errorMsg + " Body: " + response.body});
            }

            return response;
        }


        std::vector<WebResponse> setOrderSettings(const std::string& API_key, const std::string& API_Secret, std::string exchange, std::string marginType = "ISOLATED", std::string assetMode = "false", std::string positionMode = "true", int leverage = 1) {  // marginType = ISOLATED/CROSSED | assetMode = "true": Multi-Assets Mode(Only In Cross Marjin)/"false": Single-Asset Mode | positionMode = "true": Hedge Mode/"false": One-way Mode | leverage = 0-125
            writeLogFile({"INFO", "BINANCE setFuturesSettings", "setFuturesSettings used"});
            const std::string baseUrl = "https://fapi.binance.com";
            const std::string marginEndPoint = "/fapi/v1/marginType";
            const std::string assetModeEndPoint = "/fapi/v1/multiAssetsMargin";
            const std::string positionEndPoint = "/fapi/v1/positionSide/dual";
            const std::string leverageEndPoint = "/fapi/v1/leverage";

            if (exchange.find("/") != std::string::npos) {
                exchange.erase(exchange.find("/"), 1);
            }

            std::vector<WebResponse> responses;
            long timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();

            // Set margin type (ISOLATED or CROSSED)
            {
                std::string query = "symbol=" + exchange + 
                    "&marginType=" + marginType + 
                    "&timestamp=" + std::to_string(timestamp);
                const std::string signature = hmac_sha256(API_Secret, query);
                responses.push_back(sendSignedRequest("POST", API_key, baseUrl + marginEndPoint, query, signature));
            }

            // Set multi-asset mode (true or false)
            {
                std::string query = "multiAssetsMargin=" + assetMode + 
                    "&timestamp=" + std::to_string(timestamp);
                const std::string signature = hmac_sha256(API_Secret, query);
                responses.push_back(sendSignedRequest("POST", API_key, baseUrl + assetModeEndPoint, query, signature));
            }

            // Set position mode (Hedge or One-way)
            {
                std::string query = "dualSidePosition=" + positionMode+ 
                    "&timestamp=" + std::to_string(timestamp);
                const std::string signature = hmac_sha256(API_Secret, query);
                responses.push_back(sendSignedRequest("POST", API_key, baseUrl + positionEndPoint, query, signature));
            }

            // Set leverage (1 - 125)
            {
                std::string query = "symbol=" + exchange + 
                    "&leverage=" + std::to_string(leverage) + 
                    "&timestamp=" + std::to_string(timestamp);
                const std::string signature = hmac_sha256(API_Secret, query);
                responses.push_back(sendSignedRequest("POST", API_key, baseUrl + leverageEndPoint, query, signature));
            }


            // Check Respomses
            for (size_t i = 0; i < responses.size(); i++) {
                auto& c = responses[i];
                c = checkResponse(c);

                if (!c.success) {
                    writeLogFile({"WARNING", "BINANCE setFuturesSettings", "Some issues were found in \"responses "+ std::to_string(i) +" \" | ErrorMSG: " + c.errorMsg + " Body: " + c.body});
                }
            }

            return responses;
        }

        // https://developers.binance.com/docs/derivatives/usds-margined-futures/trade/rest-api
        WebResponse placeOrder(const std::string& API_key, const std::string& API_Secret, const std::string& orderId, std::string exchange, std::string orderType, std::string side,  double quantity, std::string positionSide = "BOTH") {
            // Futures
            std::string fBaseUrl = "https://fapi.binance.com";
            std::string fEndPoint = "/fapi/v1/order";

            if (exchange.find("/") != std::string::npos) {
                exchange.erase(exchange.find("/"), 1);
            }


            WebResponse response;
            long timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
            std::string query = "newClientOrderId=" + orderId + 
                "&symbol=" + exchange + 
                "&side=" + side + 
                "&type=" + orderType + 
                "&positionSide=" + positionSide + 
                "&quantity=" + std::to_string(quantity) + 
                "&timestamp="+ std::to_string(timestamp);

            const std::string signature = hmac_sha256(API_Secret, query);


            response = sendSignedRequest("POST", API_key, fBaseUrl + fEndPoint, query, signature);


            // Check Response
            response = checkResponse(response);
            if (!response.success) {
                writeLogFile({"WARNING", "BINANCE placeOrder", "Some issues were found in \"response\" | ErrorMSG: " + response.errorMsg + " Body: " + response.body});
            }

            return response;
        }

        WebResponse setTPOrSL(const std::string& API_key, const std::string& API_Secret, const std::string& orderId, std::string exchange, std::string orderType, std::string side, double quantity, double stopPrice, std::string positionSide = "BOTH", std::string timeInForce = "GTC") {  // stopPrice = TRIGGER_PRICE | timeInForce = GTC/IOC/FOK
            writeLogFile({"INFO", "BINANCE setTPOrSL", "setTPOrSL used"});
            // For TP: TAKE_PROFIT_MARKET
            // For SL: STOP_MARKET
            // Futures
            const std::string fBaseUrl = "https://fapi.binance.com";
            const std::string fEndPoint = "/fapi/v1/order";


            if (exchange.find("/") != std::string::npos) {
                exchange.erase(exchange.find("/"), 1);
            }


            WebResponse response;
            long timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
            std::string query = "newClientOrderId=" + orderId + 
                "&symbol=" + exchange + 
                "&type=" + orderType + 
                "&side=" + side + 
                "&positionSide=" + positionSide + 
                "&quantity=" + std::to_string(quantity) + 
                "&stopPrice=" + std::to_string(stopPrice) + 
                "&timeInForce=" + timeInForce +
                "&timestamp="+ std::to_string(timestamp);

            const std::string signature = hmac_sha256(API_Secret, query);


            response = sendSignedRequest("POST" ,API_key, fBaseUrl + fEndPoint, query, signature);


            // Check Response
            response = checkResponse(response);
            if (!response.success) {
                writeLogFile({"WARNING", "BINANCE setTPOrSL", "Some issues were found in \"response\" | ErrorMSG: " + response.errorMsg + " Body: " + response.body});
            }

            return response;
        }

        WebResponse cancelOrder(const std::string& API_key, const std::string& API_Secret, const std::string& orderId, std::string exchange) {
            writeLogFile({"INFO", "BINANCE cancelOrder", "cancelOrder used"});
            // Can only be used in open orders/Could not be used in filled orders.
            const std::string fBaseUrl = "https://fapi.binance.com";
            const std::string fEndPoint = "/fapi/v1/order";


            if (exchange.find("/") != std::string::npos) {
                exchange.erase(exchange.find("/"), 1);

            }


            WebResponse response;
            long timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
            std::string query = "origClientOrderId=" + orderId + 
                "&symbol=" + exchange + 
                "&timestamp="+ std::to_string(timestamp);

            const std::string signature = hmac_sha256(API_Secret, query);


            response = sendSignedRequest("DELETE" ,API_key, fBaseUrl + fEndPoint, query, signature);


            // Check Response
            response = checkResponse(response);
            if (!response.success) {
                writeLogFile({"WARNING", "BINANCE cancelOrder", "Some issues were found in \"response\" | ErrorMSG: " + response.errorMsg + " Body: " + response.body});
            }

            return response;
        }

        void closeOrder() {
            writeLogFile({"ERROR", "BINANCE closeOrder", "closeOrder function is unavailable."});
            exit(1);
        }
    }
}
