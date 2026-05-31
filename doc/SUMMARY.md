# QTrade Documentation

## Architecture
- [Architecture Overview](architecture.md) — Workspace structure, dependency chain, data flow, key design decisions

## Application Layer (`app/qtrade`)
- [main.rs](app/qtrade/main.md) — Entry point (empty, autobin-discovered)
- [S_Backtest](app/qtrade/bin/S_Backtest.md) — MACD backtest binary
- [S_Futuretest](app/qtrade/bin/S_Futuretest.md) — Futures backtest stub
- [S_Real](app/qtrade/bin/S_Real.md) — Live trading stub

## Library Crates (`libs/`)

### Exchange & Data
- [common](libs/exchange/common.md) — Shared domain types: `Kline`, `Exchange`, `Direction`, `OrderType`, `PositionResult`
- [binance](libs/exchange/binance.md) — Binance REST API client for kline data

### Strategy & Analysis
- [strategy](libs/analyse/strategy/strategy.md) — `Strategy` enum (currently only `Macd`)
- [macd](libs/analyse/strategy/macd.md) — MACD entry detection, protection rules, backtest engine

### Order Management
- [order](libs/order.md) — Position lifecycle: open, check TP/SL, aggregate statistics

### Configuration & Utilities
- [config](libs/config.md) — 3-tier configuration loading (defaults → file → env vars)
- [exit-code](libs/exit-code.md) — Process exit code constants
