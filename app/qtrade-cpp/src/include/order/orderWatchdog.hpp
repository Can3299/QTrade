#pragma once
#include <string>
#include <vector>

#include "variable.h"
#include "watchdog.hpp"
#include "ExtraLog.hpp"
#include "json.hpp"
#include "network.hpp"
#include "order/order.hpp"
#include "order/broker/Binance/binance.hpp"


extern ExtraLog WatchdogLog;


namespace order {
    class OrderWatchdog : Watchdog {
        public:
            struct Settings {
                enum RealOrderIdSuffix {OrderIndex, OrderQuantity, OrderEntryPrice, OrderTPPrice, OrderSLPrice, SignalReason, OrderEntryNotes};

                bool tryToFix = true;
                bool crashInAnError = false;
                std::string openOrderIdPrefix = "OR_";
                std::string tpOrderIdPrefix = "TP_";
                std::string slOrderIdPrefix = "SL_";
                RealOrderIdSuffix orderIdSuffix = RealOrderIdSuffix::OrderIndex;
            };

        private:
            const std::string& API_Key;
            const std::string& API_Secret;
            const Settings settings;

            std::vector<Entry>& orders;
            const std::vector<Candle>& chartData;

        public:
            OrderWatchdog(std::vector<Entry>& orderData, const std::vector<Candle>& chartData, const std::string& API_KeyData, const std::string& API_SecretData, const Settings& settingsData) : orders(orderData), chartData(chartData), API_Key(API_KeyData), API_Secret(API_SecretData), settings(settingsData) {

            }


            std::vector<Entry> getRealOrders(const std::string& API_Key, const std::string& API_Secret, const std::string& symbol) {
                WebResponse response = binance::spot::getOpenOrder(API_Key, API_Secret);
                if (!response.success) {
                    return {};
                }

                
            }


            void checkOrders() {
                // Get Real Orders
                json jOpenOrders = json::parse(binance::spot::getOpenOrder(API_Key, API_Secret, "").body);

                if (!jOpenOrders.is_array() || jOpenOrders.empty()) {
                    WatchdogLog.write({"INFO", "ORDERWATCHDOG check", "The return value is not an array or is empty."});
                    return;
                }


                
                for (auto& order : orders) {
                    std::string baseCurrency = order.exchange.substr(0, order.exchange.find("/"));  // Return character before "/" in "exchange"
                    std::string quoteCurrency = order.exchange.substr(order.exchange.find("/") + 1);  // Return character after "/" in "exchange"

                    switch (order.status) {
                        case Entry::Result::Wait:
                            // Pass
                            continue;

                        case Entry::Result::Open: {
                            double holding = binance::spot::getBalance(API_Secret, API_Key, baseCurrency);

                            if (holding == -1.0) {
                                WatchdogLog.write({"ERROR", "ORDERWATCHDOG check", "Can not get \"holding\" data."});

                                if (settings.crashInAnError) {
                                    throw std::runtime_error("Can not get \"holding\" data.");
                                }

                            } else if (order.quantity > holding) {
                                WatchdogLog.write({"WARNING", "ORDERWATCHDOG check", "\"order.quantity\" and \"holding\" do not match. \"order\" is reopening."});

                                if (settings.tryToFix) {
                                    WatchdogLog.write({"INFO", "ORDERWATCHDOG check", "\"order\" is reopening."});


                                    WebResponse orderResponse = binance::spot::placeOrder(API_Key, API_Secret, "Watchdog_OR_" + std::to_string(order.index), order.exchange, ((order.direction == Entry::Direction::Long) ? binance::Side::Buy : binance::Side::Sell), binance::OrderType::Market, order.quantity);

                                    if (orderResponse.success) {
                                        WatchdogLog.write({"INFO", "main", "Opening a new Position | orderId: Watchdog_OR_" + std::to_string(order.index)});

                                        const WebResponse setTPOrSLResponse = binance::spot::setTPOrSL(API_Key, API_Secret, "Watchdog_TP-SL_" + std::to_string(order.index), order.exchange, ((order.direction == order::Entry::Direction::Long) ? binance::Side::Buy : binance::Side::Sell), order.quantity, order.TPPrice, order.SLPrice, binance::TimeInForce::GTC);
                                    } else {
                                        WatchdogLog.write({"ERROR", "BINANCE placeOrder", "Some issues were found in \"response\". | ErrorMSG: " + orderResponse.errorMsg + " Body: " + orderResponse.body});

                                        if (settings.crashInAnError) {
                                            throw std::runtime_error("Some issues were found in \"response\".");
                                        }
                                    }

                                    returnResponses.push_back(orderResponse);
                                }

                            }
                            
                            continue;
                        } case Entry::Result::TP: {

                        }
                        case Entry::Result::SL:
                        case Entry::Result::Close:
                        case Entry::Result::Fail:
                            returnResponses.push_back(binance::spot::placeOrder(API_Key, API_Secret, "Watchdog_OR_" + std::to_string(order.index), order.exchange, ((order.direction == Entry::Direction::Long) ? binance::Side::Buy : binance::Side::Sell), binance::OrderType::Market, order.quantity));
                            continue;

                        case Entry::Result::ExitFail:
                            continue;
                    }
                }
            }
    };
}