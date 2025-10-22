# ROADMAP
This file contains the project's future plans and development goals.
Plans are listed according to priority and estimated timeline.

- 🟢 Added
- 🟡 Changed
- 🟠 Deprecated
- 🟣 Removed
- 🟤 Fixed
- 🔵 Security

- - -

- [x] 🟢 A `result section` has been added to the end of every mode in `QTrade/tests/include/order/platform/Binance/binanceTest.cpp`.
- [x] 🟤 The `setTPOrSL` functions that did not work in `0) Real(Binance)` mode in `QTrade/tests/include/analysis/strategies/S_MACD` have been fixed.
- [x] 🟤 The `cancelOrder` function provided by `QTrade/tests/include/order/platform/Binance/binance.hpp`, which was not working properly in `QTrade/tests/include/analysis/strategies/S_MACD/MACDTest.cpp`, has been fixed.
- [x] 🟤 The issue of incorrectly identifying “TakeProfit” with the wrong RR in `QTrade/src/include/order/order.hpp` has been fixed.
- [x] 🟡 The `WebResult struct` has been implemented in `QTrade/src/include/order/platform/Binance/binance.hpp` to achieve better function results.
- [ ] 🟢 A `margin` has been added to `entryProtection` in `QTrade/src/include/order/order.hpp`.
- [ ] 🟡 The `getQuantityStepSize` has been rewritten to be compatible with the `QTrade/src/include/order/platform/Binance/binance.hpp` header.
- [ ] 🟡 The parameters of the functions in `QTrade/tests/include/order/platform/Binance/binance.hpp` have been changed to more suitable variable types.
- [x] 🟡 All functions within `QTrade/src/include/order/order.hpp` have been checked.
- [x] 🟡 Variables defined as "btc/usdc" were renamed `exchange`, while variables defined only as "usdc" were renamed `symbol`.
- [ ] 🟢 Add examples to all questions in `QTrade/tests/include/General/network/networkTest.cpp`.
- [ ] 🟢 In `QTrade/src/include/order/order.hpp`, define the profit and loss variables for each transaction.
- [ ] 🟡 `checkCount` and `networkErrorCount` are defined as `size_t` variables in all files.
