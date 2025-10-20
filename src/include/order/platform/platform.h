#pragma once
#include <string>
#include <functional>

// ====================
// PLATFORM API STRUCT
// ====================


enum marketKind {Spot, Futures};
enum marginKind {Total ,Available, Locked};


struct PlatformAPI {
    // Function 1 = getBalance
    std::function<void(

    )> getBalance;

    // Function 2 = getQuantityStepSize
    std::function<void(

    )> getQuantityStepSize;


    // Function 3 = setSpotSettings
    std::function<void(

    )> setSpotSettings;

    // Function 4 = setFuturesSettings
    std::function<void(

    )> setFuturesSettings;


    // Function 5 = placeSpotOrder
    std::function<void(

    )> placeSpotOrder;

    // Function 6 = placeFuturesOrder
    std::function<void(

    )> placeFuturesOrder;

    // Function 7 = setTPOrSL
    std::function<void(

    )> setTPOrSL;


    // Function 8 = cancelSpotOrder
    std::function<void(

    )> cancelSpotOrder;

    // Function 9 = cancelFuturesOrder
    std::function<void(

    )> cancelFuturesOrder;

    // Function 10 = closeSpotOrder
    std::function<void(

    )> closeSpotOrder;

    // Function 11 = closeFuturesOrder
    std::function<void(

    )> closeFuturesOrder;
};
