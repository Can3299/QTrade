# `binance` — Binance API Client

## Purpose

Provides an async HTTP client for fetching kline (candlestick) data from the Binance spot market REST API. The crate depends on `reqwest` for HTTP and `common` for the `Kline` type.

---

## Error Type

### `BinanceError`

```rust
pub enum BinanceError {
    Network(reqwest::Error),
    Parse(String),
    Api(String),
}
```

| Variant | Condition |
|---------|-----------|
| `Network(err)` | HTTP failure (connection, timeout, non-2xx status) |
| `Parse(msg)` | JSON deserialization or kline field parse failure |
| `Api(msg)` | Binance-specific API error (reserved for future use) |

Implements `Display` and `std::error::Error`. The `Network` variant returns the inner `reqwest::Error` via `source()`.

**Conversion:** `From<reqwest::Error>` is implemented, so the `?` operator works directly on reqwest calls.

---

## Enums

### `KlinesInterval`

Maps to Binance's kline interval parameter. Each variant has a serde rename attribute matching the API format.

```rust
#[derive(Debug, Clone, Copy, PartialEq, Serialize, Deserialize)]
pub enum KlinesInterval {
    #[serde(rename = "1s")]  Sec1,
    #[serde(rename = "1m")]  Min1,
    #[serde(rename = "3m")]  Min3,
    #[serde(rename = "5m")]  Min5,
    #[serde(rename = "15m")] Min15,
    #[serde(rename = "30m")] Min30,
    #[serde(rename = "1h")]  Hour1,
    #[serde(rename = "2h")]  Hour2,
    #[serde(rename = "4h")]  Hour4,
    #[serde(rename = "6h")]  Hour6,
    #[serde(rename = "8h")]  Hour8,
    #[serde(rename = "12h")] Hour12,
    #[serde(rename = "1d")]  Day1,
    #[serde(rename = "3d")]  Day3,
    #[serde(rename = "1w")]  Week1,
    #[serde(rename = "1M")]  Month1,
}
```

All 16 intervals supported by Binance. The `Display` impl returns the same short strings (`"1m"`, `"1h"`, etc.).

---

## Functions

### `get_binance_klines_spot()`

```rust
pub async fn get_binance_klines_spot(
    client: &Client,
    symbol: &str,
    timeframe: KlinesInterval,
    limit: Option<u16>,
    start_time: Option<u64>,
    end_time: Option<u64>,
    base_url: &str,
) -> Result<Vec<Kline>, BinanceError>
```

Fetches historical kline data from the Binance spot API.

**Parameters:**

| Parameter | Type | Description |
|-----------|------|-------------|
| `client` | `&Client` | Shared `reqwest::Client` (reused for connection pooling) |
| `symbol` | `&str` | Trading pair, e.g. `"BTCUSDT"` (auto-uppercased) |
| `timeframe` | `KlinesInterval` | Candle interval |
| `limit` | `Option<u16>` | Max candles to return (Binance default: 500, max: 1000) |
| `start_time` | `Option<u64>` | Filter by start timestamp (ms) |
| `end_time` | `Option<u64>` | Filter by end timestamp (ms) |
| `base_url` | `&str` | Full URL path, e.g. `"https://api.binance.com/api/v3/klines"` |

**Request:**
```
GET {base_url}?symbol={SYMBOL}&interval={timeframe}[&limit=N][&startTime=...][&endTime=...]
```

**Response processing:**
1. Sends GET request with query parameters.
2. Checks HTTP status via `error_for_status()`.
3. Deserializes response body as `Vec<Vec<serde_json::Value>>`.
4. Maps each inner array through `Kline::try_from()`.
5. Collects into `Vec<Kline>`, converting any `KlineError` to `BinanceError::Parse`.

**Error conditions:**
- Network failure (connection refused, timeout) → `BinanceError::Network`
- Non-2xx HTTP status → `BinanceError::Network`
- JSON deserialization failure → `reqwest::Error` mapped through `From`
- Kline field parse failure → `BinanceError::Parse`

```rust
// Example:
let client = Client::new();
let klines = get_binance_klines_spot(
    &client,
    "BTCUSDT",
    KlinesInterval::Min5,
    Some(100),
    None,
    None,
    "https://api.binance.com/api/v3/klines",
).await?;
```

---

## Tests

| Test | What it validates |
|------|-------------------|
| `test_klines_interval_display` | All 16 intervals display correctly |
| `test_klines_interval_serde_roundtrip` | JSON serialize/deserialize round-trips for all intervals |
| `test_binance_error_display` | Error display formatting |
