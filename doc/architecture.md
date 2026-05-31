# Architecture Overview

## Purpose

QTrade is a **Rust-based algorithmic trading engine**. It fetches historical kline (candlestick) data, computes technical indicators, detects entry signals, manages simulated positions, and reports performance results.

---

## Workspace Structure

The `Cargo.toml` at the project root defines 8 workspace members (`resolver = "2"`, `edition = "2024"`), plus the external crate `qtrade-indicators`:

| Crate | Path | Role |
|-------|------|------|
| `qtrade` | `app/qtrade/` | Binary entry point (backtest, real trading, future test stubs) |
| `macd` | `libs/analyse/strategy/macd/` | MACD strategy: entry detection, protection rules, backtest loop |
| `strategy` | `libs/analyse/strategy/strategy/` | Strategy enum (currently only `Macd`) |
| `common` | `libs/exchange/common/` | Shared domain types (`Kline`, `Exchange`, `Direction`, etc.) |
| `order` | `libs/order/` | Position lifecycle management |
| `binance` | `libs/exchange/binance/` | Binance REST API client |
| `config` | `libs/config/` | Configuration loading with 3-tier override |
| `exit-code` | `libs/exit-code/` | Process exit code constants |

The [qtrade-indicators](https://crates.io/crates/qtrade-indicators) crate (published on crates.io, `"0.1.0"`) provides all technical indicator computations as feature-gated modules: `supertrend`, `median_price`, `atr`, `wf`, `macd`. It is not a workspace member — both `qtrade` and `macd` depend on it by version only.

---

## Dependency Chain

```
qtrade (binary)
 ├── macd              (strategy_test feature)
 │    ├── qtrade-indicators (external, features: macd, supertrend, median_price, atr, wf)
 │    ├── order
 │    └── common
 ├── config
 ├── binance           (depends on common)
 ├── order             (depends on common)
 ├── strategy          (no deps)
 └── common
```

---

## Data Flow: Backtest Pipeline

The end-to-end flow inside `S_Backtest.rs`:

```
┌──────────────────────────────────────────────────────────────────────┐
│ Settings::load()                                                     │
│  1. Parse bundled default TOML (config/setting.toml via include_str!)│
│  2. Read file from disk (config/setting.toml), merge on top          │
│  3. Apply QTRADE__* environment variable overrides                   │
│  4. Deserialize into typed Settings struct                           │
└─────────────────────┬────────────────────────────────────────────────┘
                      │
                      ▼
┌─────────────────────────────────────────────────────────────────────┐
│ Parse typed config structs:                                         │
│  - parse_timeframe(), parse_direction(), parse_smooth_engine(), ... │
│  - Build SettingWf, SettingAtr, SettingSupertrend, SettingMacd      │
│  - Build AccountStatus, EntryProtectionOrder, EntryProtectionMacd   │
└─────────────────────┬───────────────────────────────────────────────┘
                      │
                      ▼
┌─────────────────────────────────────────────────────────────────────┐
│ get_binance_klines_spot(&client, symbol, timeframe, limit, ...)     │
│  - GET /api/v3/klines on Binance                                    │
│  - Parse raw JSON → Vec<Kline> via Kline::try_from()                │
└─────────────────────┬───────────────────────────────────────────────┘
                      │
                      ▼
┌─────────────────────────────────────────────────────────────────────┐
│ backtest_macd(chart_data, settings...)                              │
│  Per-candle loop (i = 0..len):                                      │
│  1. Compute indicators incrementally:                               │
│     - median_price (high+low/2)                                     │
│     - ATR (TR → smoothed)                                           │
│     - Supertrend (median + ATR * factor)                            │
│     - MACD (fast EMA, slow EMA, signal EMA)                         │
│     - Williams Fractals (on incremental data — no look-ahead)       │
│  2. find_entry_macd() — detect histogram zero-crossings             │
│     - Check protection rules (trend, side, zero-line tolerance)     │
│     - Build Position with SL/TP from fractal + risk/reward          │
│  3. open_position() — validate and accept positions                 │
│  4. check_position() — simulate TP/SL hits per candle               │
│  5. Accumulate backtest_chart_data for incremental fractal calc     │
└─────────────────────┬───────────────────────────────────────────────┘
                      │
                      ▼
┌──────────────────────────────────────────────────────────────────────┐
│ Print Results:                                                       │
│  - Deactive positions (closed) with PnL                              │
│  - Active positions (open) with unrealized PnL                       │
│  - Summary: balance change, TP/SL/fail counts                        │
└──────────────────────────────────────────────────────────────────────┘
```

---

## Key Design Decisions

### Feature-Gated Modules
Every technical indicator is a separate feature. The binary explicitly selects only what it needs. This keeps compile times lower and allows future consumers to opt in to only the required indicators.

### Look-Ahead Bias Prevention
Williams Fractals are recomputed **on each iteration of the incremental `backtest_chart_data`** rather than on the full dataset. This ensures that at candle `i`, only data up to `i` is visible — no future information leaks into the fractal signal.

### 3-Tier Configuration
```
Defaults (bundled) ← File on disk ← Environment variables (QTRADE__*)
```
Each level overrides the previous. Environment variables are parsed as TOML inline values, supporting integers, floats, bools, strings, and arrays.

### Decimal Arithmetic
The `rust_decimal` crate is used for all monetary values (entry price, SL, TP, PnL, balance, margin). This avoids floating-point accumulation errors in financial calculations.

### Error Propagation
Each layer defines its own error enum and maps lower-level errors into domain-appropriate variants:
- `KlineError` → `BinanceError::Parse`
- `IndicatorError` → `MacdError` (each variant mapped explicitly)
- `PositionError` → `MacdError` (abort or continue depending on severity)

---

## Concurrency Model

The `S_Backtest` binary uses `#[tokio::main]` only to support the async `reqwest` call to Binance. The backtest logic itself is purely synchronous. Future `S_Real` and `S_Futuretest` binaries are expected to use async for websocket streams and order management, which is why the infrastructure is already in place.

---

## Exit Codes

| Code | Constant | Meaning |
|------|----------|---------|
| 0 | `exit_code::SUCCESSFUL` | Normal completion |
| 1 | `exit_code::USER_INPUT` | Configuration error (invalid LOG_LEVEL) |
