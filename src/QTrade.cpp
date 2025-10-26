#include <cstddef>
#include <iostream>
#include <string>
#include <vector>

#define STRATEGY_USE_TESTING

#include "ExtraLog.hpp"
#include "ASCIIColors.hpp"
#include "analysis/strategies/strategies.hpp"  // Include all Strategies
#include "analysis/indicators/indicators.hpp"  // Include all Indicators

using namespace std;


inline constexpr const char* name = "QTrade";
inline constexpr const char* developer = "Quatrium";
inline constexpr const char* version = "1.0.0";
inline constexpr const char* lastUpdateTime = "2025-10-08";


// TUI
inline string returnQTradeLogo() {
    return string(R"(
 _____   ______                  __
/\  __`\/\__  _\  by)") + developer + string(R"(   /\ \
\ \ \/\ \/_/\ \/ _ __    __     \_\ \     __
 \ \ \ \ \ \ \ \/\`'__\/'__`\   /'_` \  /'__`\
  \ \ \\'\\ \ \ \ \ \//\ \L\.\_/\ \L\ \/\  __/
   \ \___\_\ \ \_\ \_\\ \__/.\_\ \___,_\ \____\
    \/__//_/  \/_/\/_/ \/__/\/_/\/__,_ /\/____/)") + "\n" +
"================================================================" + "\n";
}

void printSelectMenu(const vector<string>& menuItems, const int& selectIndex) {
    if (menuItems.empty()) {
        return;
    }


    for (size_t i = 0; i < menuItems.size(); i++) {
        if (menuItems[i] == "QTradeLogo") {
            cout << returnQTradeLogo();

        } else if (menuItems[i] == "\n" || menuItems[i] == "<spacer>") {
            cout << endl;
            continue;
        }

        if (i == selectIndex) {
            cout << coloredText(menuItems[i], 0, 240, 0) << endl;

        } else {
            cout << menuItems[i] << endl;

        }
    }


    return;
}


int main(int argc, char* argv[]) {
    vector<string> menuItems = {
        "Start",
        "Bots",
        "Info",
        "\n",
        "Settings",
        "About",
        "Exit"
    };
    int selectedMenuIndex = 1;

    while (true) {
    
    }
}