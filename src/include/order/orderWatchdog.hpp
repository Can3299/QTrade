#pragma once
#include <string>
#include <vector>

#include "variable.h"
#include "watchdog.hpp"
#include "network.hpp"
#include "order/order.hpp"
#include "order/platform/Binance/binance.hpp"

namespace order {
    class OrderWatchdog : Watchdog {
        public:
            struct Settings {
                enum RealOrderIdSuffix {OrderIndex, OrderQuantity, OrderEntryPrice, OrderTPPrice, OrderSLPrice, SignalReason, OrderEntryNotes};

                std::string openOrderIdPrefix = "OR_";
                std::string tpOrderIdPrefix = "TP_";
                std::string slOrderIdPrefix = "SL_";
                RealOrderIdSuffix orderIdSuffix = RealOrderIdSuffix::OrderIndex;
            };

        private:
            const std::string& API_Key;
            const std::string& API_Secret;

            std::vector<Entry>& orders;
            const std::vector<Candle>& chartData;

        public:
            OrderWatchdog(std::vector<Entry>& orderData, const std::vector<Candle>& chartData, const std::string& API_Key, const std::string& API_Secret) : orders(orderData), chartData(chartData), API_Key(API_Key), API_Secret(API_Secret) {

            }


            void check() override{
                // Get Real Orders
                WebResponse openOrders = binance::spot::getOpenOrder(API_Key, API_Secret, "");

                
                for (auto& order : orders) {
                    switch (order.status) {
                        case Entry::Result::Wait:
                            // Pass
                            break;

                        case Entry::Result::Open:

                        case Entry::Result::TP:
                        case Entry::Result::SL:
                        case Entry::Result::Close:
                        case Entry::Result::Fail:
                            returnResponses.push_back(binance::spot::placeOrder(API_Key, API_Secret, "Watchdog_OR_" + std::to_string(order.index), order.exchange, ((order.direction == Entry::Direction::Long) ? binance::Side::Buy : binance::Side::Sell), binance::OrderType::Market, order.quantity));
                            break;

                        case Entry::Result::ExitFail:
                            break;
                    }
                }
            }
    };
}