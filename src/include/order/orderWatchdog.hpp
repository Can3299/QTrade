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
        private:
            const std::string& API_Key;
            const std::string& API_Secret;

            std::vector<Entry>& orders;
            const std::vector<Candle>& chartData;

        public:
            OrderWatchdog(std::vector<Entry>& orderData, const std::vector<Candle>& chartData, const std::string& API_Key, const std::string& API_Secret) : orders(orderData), chartData(chartData), API_Key(API_Key), API_Secret(API_Secret) {

            }


            void check() override{
                for (auto& order : orders) {
                    // If the order cannot be opened
                    if (order.status != Entry::Result::Wait) {
                        
                        returnResponses.push_back(binance::spot::placeOrder(API_Key, API_Secret, "Watchdog_OR_" + std::to_string(order.index), order.exchange, ((order.direction == Entry::Direction::Long) ? binance::Side::Buy : binance::Side::Sell), binance::OrderType::Market, order.quantity));
                    }


                    // If the order cannot be closed
                    if (order.status != Entry::Result::Open) {
                        if (order.status == Entry::Result::TP || order.status == Entry::Result::SL) {

                        } else if (order.status == Entry::Result::Fail) {

                        } else if (order.status == Entry::Result::ExitFail) {
                            
                        }
                    }
                }
            }
    };
}