#pragma once

#include "order/broker/Binance/binance.hpp"


namespace brokers {
    enum Brokers {Binance};

    class broker {
        protected:
            Brokers brokerName;
        public:

    };
}