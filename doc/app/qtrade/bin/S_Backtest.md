# `S_Backtest` — Backtest Binary

## Purpose

The main executable for running MACD strategy backtests against historical data. It orchestrates the full pipeline: configuration loading, data fetching, strategy execution, and result reporting.

---

## Entry Point

```rust
#[tokio::main]
async fn main() -> Result<(), Box<dyn Error>>
```

Uses the `tokio` runtime only for the async `reqwest` call to Binance. The backtest logic itself is synchronous.

---

## Pipeline Steps

### 1. Initialize Tracing

```rust
config::init_tracing();
```

Sets up `tracing_subscriber` with log level from the `LOG_LEVEL` env var (default: `INFO`). Any invalid value causes `exit(1)`.

### 2. Load Configuration

```rust
let settings: Settings = Settings::load()?;
```

3-tier override: bundled defaults → file → environment variables. See [config documentation](../libs/config.md).

### 3. Parse Configuration into Typed Structs

A series of `parse_*` helper functions convert string config values into typed enums:

| Function | Input | Output | Error |
|----------|-------|--------|-------|
| `parse_timeframe(s)` | `"Min5"`, `"Day1"`, etc. | `binance::KlinesInterval` | `ConfigError` (invalid string) |
| `parse_direction(s)` | `"Long"`, `"Short"` | `common::Direction` | `ConfigError` |
| `parse_risk_calculation_unit(s)` | `"Balance"`, `"Margin"` | `order::RiskCalculationUnit` | `ConfigError` |
| `parse_smooth_engine(s)` | `"SMA"`, `"RMA"`, etc. | `qtrade_indicators::average_true_range::SmoothEngine` | `ConfigError` |
| `parse_protection_candle(s)` | `"AnalyzedCandle"`, `"LastCandle"`, etc. | `macd::ProtectionCandle` | `ConfigError` |
| `parse_same_entry_check_type(s)` | `"Symbol"`, `"Direction"`, etc. | `order::SameEntryCheckType` | `ConfigError` |

All 16 `KlinesInterval` variants and 16 `SameEntryCheckType` variants are mapped individually. See the full match arms in the source at `S_Backtest.rs:43–139`.

**Validation checks:**
- `suitable_position_direction` must have exactly 2 values if non-empty.
- `same_entry_check` is collected into `Vec<SameEntryCheckType>`.
- `risk_reward_radio_percentage` must have exactly 2 values.

**Numeric conversions:**
```rust
let balance: Decimal = Decimal::from_f64(settings.account.balance)
    .ok_or("Invalid account.balance value in config")?;
```
All f64 config values are converted to `Decimal`, returning a string error on invalid input (NaN, infinity). The `.ok_or()` converts `Option<Decimal>` into `Result<Decimal, &str>`, which `Box<dyn Error>` accepts.

### 4. Fetch Chart Data from Binance

```rust
let chart_data: Vec<common::Kline> = get_binance_klines_spot(
    &client,
    symbol,
    timeframe,
    chart_data_limit,   // Some(kline_limit)
    None,               // start_time (not used)
    None,               // end_time (not used)
    base_url,
).await?;
```

Fetches the most recent `kline_limit` candles from Binance. See [binance documentation](../libs/exchange/binance.md).

### 5. Run Backtest

```rust
let positions: Positions = macd::backtest_macd(
    &chart_data,
    &setting_wf, &setting_atr, &setting_supertrend,
    &setting_imacd, &setting_macd, &setting_order,
    &account_status, symbol,
)?;
```

See [macd documentation](../libs/analyse/strategy/macd.md) for details.

### 6. Print Results

Prints three sections to stdout:

**Deactive Positions** — closed positions with their status, timestamps, prices, quantity, and PnL.

**Active Positions** — open positions with their current state and PnL.

**Summary:**
```
Total Balance Change: <Decimal>
Total Positions: <count>
Number of Active Position: <count>
Number of Deactive Position: <count>
Total Open Position: <count>
Total Close Position: <count>
Total Fail Position: <count>
Total TP Position: <count>
Total SL Position: <count>
```

---

## Helper Struct

### `DispOpt<'a, T: Display>`

```rust
struct DispOpt<'a, T: fmt::Display>(&'a Option<T>, &'static str);
```

Wraps `Option<T>` for display: renders the inner value if `Some`, otherwise renders a fallback string.

**Usage:**
```rust
println!("{}", DispOpt(&position.close_time, "position_open"));
// Prints the close_time if set, otherwise "position_open"
```

