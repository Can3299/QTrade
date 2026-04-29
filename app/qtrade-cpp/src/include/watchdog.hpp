#pragma once
#include <vector>
#include "network.hpp"


class Watchdog {
    private:

    protected:
        std::vector<WebResponse> returnResponses;

    public:
        virtual void check() {

        }


        virtual ~Watchdog() {

        }
};