# `common` — Shared Domain Types

## Purpose

The `common` crate defines the fundamental domain types used across all other crates: kline/candlestick data, exchange identifiers, order types, position states, and trading directions. It is the lowest-level library in the dependency chain — every other crate except `strategy`, `exit-code`, and `config` depends on it.

---

## Enums

### `Exchange`

Identifies which exchange or trading environment is being used.

```rust
#[derive(Debug, Clone, Copy, Default, PartialEq)]
pub enum Exchange {
    #[default]
    PaperTrading,
    Binance,
}
```

- **`PaperTrading`** — simulated environment; used by default and throughout backtesting.
- **`Binance`** — reserved for live trading.

The `Display` impl produces `"PaperTrading"` or `"Binance"`.

---

### `OrderType`

The kind of order to submit.

```rust
#[derive(Debug, Clone, Copy, Default, PartialEq)]
pub enum OrderType {
    #[default]
    Market,
    Limit,
    StopMarket,
    StopLimit,
    TrailingStop,
    Oco,
    AlgoOrder,
}
```

- **`Market`** — default. Used by the strategies entry logic.
- Other variants exist for future real-trading support.

The `Display` impl produces human-readable strings (`"Stop Market"`, `"Trailing Stop"`, etc.).

---

### `PositionResult`

The lifecycle state of a position.

```rust
#[derive(Debug, Clone, Copy, Default, PartialEq)]
pub enum PositionResult {
    #[default]
    Pending,
    Open,
    Tp,
    Sl,
    Close,
    Fail,
    OpenFail,
    CloseFail,
}
```

| Variant | Meaning |
|---------|---------|
| `Pending` | Created but not yet executed |
| `Open` | Active (monitoring for TP/SL) |
| `Tp` | Closed by take-profit |
| `Sl` | Closed by stop-loss |
| `Close` | Closed manually |
| `Fail` | Generic failure |
| `OpenFail` | Failed to open |
| `CloseFail` | Both TP and SL triggered simultaneously |

---

### `Direction`

Trade direction.

```rust
#[derive(Debug, Clone, Copy, Default, PartialEq)]
pub enum Direction {
    #[default]
    Long,
    Short,
}
```

---

### `KlineError`

Parsing errors when constructing a `Kline` from raw JSON.

```rust
pub enum KlineError {
    IncompleteData,
    ParseField(&'static str),
    InvalidValue(&'static str, String),
}
```

| Variant | Condition |
|---------|-----------|
| `IncompleteData` | Input `Vec` has fewer than 11 elements |
| `ParseField(name)` | Field is the wrong JSON type (e.g. non-numeric for a price) |
| `InvalidValue(name, msg)` | String-parsed field (e.g. `"50000.5"`) fails to parse as `f64` |

Implements both `Display` and `std::error::Error`.

---

## Struct

### `Kline`

A single candlestick (ohlcv) data point from an exchange. Compatible with Binance's kline API format.

```rust
#[derive(Debug, Clone, Copy, Serialize, Deserialize, PartialEq)]
#[serde(try_from = "Vec<serde_json::Value>")]
pub struct Kline {
    pub open_time: u64,
    pub open: f64,
    pub high: f64,
    pub low: f64,
    pub close: f64,
    pub volume: f64,
    pub close_time: u64,
    pub quote_asset_volume: f64,
    pub number_of_trades: u64,
    pub taker_buy_base_asset_volume: f64,
    pub taker_buy_quote_asset_volume: f64,
}
```

**Fields** (corresponding to Binance kline array indices `[0..10]`):

| Index | Field | JSON Type | Description |
|-------|-------|-----------|-------------|
| 0 | `open_time` | `u64` | Opening timestamp (ms) |
| 1 | `open` | `f64` (string) | Open price |
| 2 | `high` | `f64` (string) | Highest price |
| 3 | `low` | `f64` (string) | Lowest price |
| 4 | `close` | `f64` (string) | Close price |
| 5 | `volume` | `f64` (string) | Base asset volume |
| 6 | `close_time` | `u64` | Closing timestamp (ms) |
| 7 | `quote_asset_volume` | `f64` (string) | Quote asset volume |
| 8 | `number_of_trades` | `u64` | Trade count |
| 9 | `taker_buy_base_asset_volume` | `f64` (string) | Taker buy base volume |
| 10 | `taker_buy_quote_asset_volume` | `f64` (string) | Taker buy quote volume |

**Deserialization note:** The `#[serde(try_from)]` attribute tells serde to attempt conversion from `Vec<serde_json::Value>` using `TryFrom`. Binance's API returns each kline as a JSON array of mixed types (numbers, strings). The kline's numeric fields that arrive as JSON strings (open, high, low, close, volume, quote_asset_volume, taker_buy_*) are parsed via `val.as_str()?.parse::<f64>()`.

#### `TryFrom<Vec<serde_json::Value>>`

```rust
impl TryFrom<Vec<serde_json::Value>> for Kline {
    type Error = KlineError;

    fn try_from(v: Vec<serde_json::Value>) -> Result<Self, Self::Error>;
}
```

**Preconditions:**
- `v.len()` must be >= 11, else `KlineError::IncompleteData`.

**Per-field parsing logic:**
- `u64` fields (`open_time`, `close_time`, `number_of_trades`): read directly with `as_u64()`, failing with `KlineError::ParseField` if the JSON value is not a number.
- `f64` fields: the JSON value is expected to be a **string** (e.g. `"50000.5"`). A closure `parse_f64` extracts the string with `as_str()`, then calls `str::parse::<f64>()`. Failure at either step produces `KlineError::ParseField` or `KlineError::InvalidValue` respectively.

```rust
// Example of successful deserialization:
let data = vec![
    json!(1000000),           // open_time
    json!("50000.5"),         // open
    json!("50100.0"),         // high
    json!("49900.0"),         // low
    json!("50050.0"),         // close
    json!("100.5"),           // volume
    json!(2000000),           // close_time
    json!("5000000"),         // quote_asset_volume
    json!(1500),              // number_of_trades
    json!("60.5"),            // taker_buy_base_asset_volume
    json!("3000000"),         // taker_buy_quote_asset_volume
];
let kline = Kline::try_from(data).unwrap();
```

---

## Tests

The test suite covers:
- **Valid 11-element vector** — all fields correctly parsed, f64 comparisons with `1e-9` tolerance
- **Incomplete data** (< 11 elements) → `KlineError::IncompleteData`
- **Invalid `open_time`** (string instead of `u64`) → `KlineError::ParseField`
- **Invalid `close`** (non-numeric string) → `KlineError::ParseField` or `KlineError::InvalidValue`
- **`open_time` as boolean** → `KlineError::ParseField`
- **Display impls** for `Exchange`, `OrderType`, `Direction`, `PositionResult`
- **Default value** of `Exchange` is `PaperTrading`
- **Error trait** — `KlineError` implements `std::error::Error`
