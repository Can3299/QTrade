# `config` — Configuration Loading

## Purpose

Provides a **3-tier configuration system** with built-in defaults, a file-based TOML override, and environment variable overrides. All configuration is deserialized into a strongly-typed `Settings` struct.

---

## Error Type

### `ConfigError`

```rust
pub enum ConfigError {
    NotFound(String),
    Parse(String),
    InvalidValue(String),
}
```

| Variant | Condition |
|---------|-----------|
| `NotFound(path)` | The file at the given path does not exist or cannot be read |
| `Parse(msg)` | TOML syntax error or deserialization mismatch |
| `InvalidValue(msg)` | A configuration string could not be parsed into the expected enum variant (e.g. invalid timeframe name, direction string, smooth engine) |

Implements `Display` and `std::error::Error`.

---

## Settings Struct

### `Settings`

Top-level configuration, loaded from TOML. Each field is a sub-section.

```rust
#[derive(Debug, Deserialize)]
pub struct Settings {
    pub binance: BinanceSettings,
    pub backtest: BacktestSettings,
    pub account: AccountSettings,
    pub indicator: IndicatorSettings,
    pub order: OrderSettings,
    pub strategy: StrategySettings,
}
```

### `BinanceSettings`

```rust
pub struct BinanceSettings {
    pub base_url: String,   // e.g. "https://api.binance.com/api/v3/klines"
}
```

### `BacktestSettings`

```rust
pub struct BacktestSettings {
    pub symbol: String,      // e.g. "BTCUSDC"
    pub timeframe: String,   // string name, parsed later by S_Backtest
    pub kline_limit: u16,    // max candles to fetch, e.g. 1000
}
```

### `AccountSettings`

```rust
pub struct AccountSettings {
    pub balance: f64,
    pub margin: f64,
    pub quantity_step_size: f64,
    pub insufficient_full_margin: bool,
    pub risk_calculation_unit: String,  // "Balance" or "Margin"
}
```

### `IndicatorSettings`

```rust
pub struct IndicatorSettings {
    pub wf: WfSettings,
    pub atr: AtrSettings,
    pub supertrend: SuperTrendSettings,
    pub macd: MacdIndicatorSettings,
}
```

```rust
pub struct WfSettings {
    pub factor: usize,
}

pub struct AtrSettings {
    pub period: usize,
    pub smooth_engine: String,   // "SMA", "SMMA", "EMA", "RMA", "WMA"
}

pub struct SuperTrendSettings {
    pub factor: f64,
}

pub struct MacdIndicatorSettings {
    pub fast_length: usize,
    pub slow_length: usize,
    pub signal_smooth: usize,
}
```

### `OrderSettings`

```rust
pub struct OrderSettings {
    pub use_protection_rules: bool,
    pub check_input_entry: bool,
    pub check_position: bool,
    pub block_non_tp_entry: bool,
    pub block_non_sl_entry: bool,
    pub suitable_position_direction: Vec<String>,
    pub same_entry_check: Vec<String>,
    pub past_entry_protection: Option<usize>,
}
```

### `StrategySettings`

```rust
pub struct StrategySettings {
    pub macd: MacdStrategySettings,
}

pub struct MacdStrategySettings {
    pub risk_reward_radio_percentage: Vec<f64>,
    pub use_protection_rules: bool,
    pub protection_candle: String,    // "AnalyzedCandle", "EntryCandle", "LastCandle"
    pub trend_protection: bool,
    pub side_protection: bool,
    pub zero_line_tolerance_protection: Option<f64>,
}
```

---

## Functions

### `Settings::load()`

```rust
pub fn load() -> Result<Self, ConfigError>
```

Implements the 3-tier override chain:

```rust
let settings = Settings::load()?;
```

**Step 1 — Embedded default:**

```rust
const DEFAULT_TOML: &str = include_str!(concat!(
    env!("CARGO_MANIFEST_DIR"),
    "/../../config/setting.toml"
));
```

The default TOML is compiled into the binary via `include_str!`. The path is relative to the **config crate's** manifest directory (`libs/config/`), resolving to the project-root `config/setting.toml`.

**Step 2 — File override:**

The `QTRADE_CONFIG_PATH` environment variable can specify a different path. Defaults to `./config/setting.toml`. If the file does not exist, returns `ConfigError::NotFound`.

The file's TOML is merged **on top of** the defaults using `merge_tables()` (recursive key-by-key override for tables, leaf-level replacement for scalars).

**Step 3 — Environment variable override:**

Every environment variable with the prefix `QTRADE__` is parsed. The prefix is stripped and the remainder is split on `__` to form a TOML key path.

```
QTRADE__BACKTEST__SYMBOL=BTCETH  →  sets backtest.symbol = "BTCETH"
QTRADE__INDICATOR__SUPERTREND__FACTOR=2.5  →  sets indicator.supertrend.factor = 2.5
```

Values are parsed via `env_value_to_toml()`, which wraps the value in `_x = <value>` and parses it as a TOML inline value. This supports:
- Integers (`42`)
- Floats (`3.14`)
- Booleans (`true`)
- Strings (fallback if not valid TOML)
- Arrays (`["a","b","c"]`)

**Final step — deserialize:**

The merged `toml::Value` is serialized back to a TOML string and deserialized into `Settings`. This round-trip ensures all defaults and overrides are resolved before serde touches the data.

---

## Helper Functions

### `init_tracing()`

```rust
pub fn init_tracing()
```

Reads the `LOG_LEVEL` environment variable (default: `INFO`) and initializes a `tracing_subscriber`. Valid values: `OFF`, `TRACE`, `DEBUG`, `INFO`, `WARN`, `ERROR`. Any other value prints an error and calls `std::process::exit(1)`.

```rust
// Example usage in binary:
config::init_tracing();
```

### `merge_tables()`

```rust
fn merge_tables(
    base: &mut toml::map::Map<String, toml::Value>,
    overlay: toml::map::Map<String, toml::Value>,
)
```

Recursively merges `overlay` into `base`. If both have a `Table` value at the same key, the merge recurses. Otherwise the overlay value replaces the base value.

### `set_nested()`

```rust
fn set_nested(
    table: &mut toml::map::Map<String, toml::Value>,
    path: &[&str],
    value: toml::Value,
)
```

Sets a value at a dotted path, creating intermediate tables as needed. Keys are lowercased. An empty path is a no-op.

### `env_value_to_toml()`

```rust
fn env_value_to_toml(value: &str) -> toml::Value
```

Wraps `value` in `_x = <value>` and attempts to parse it as a TOML table. If parsing fails, the raw string is returned as `toml::Value::String`. A warning is logged if the parsed table lacks the `_x` key.

---

## Parse Functions

Six public `parse_*` functions convert string configuration values into strongly-typed enums. All return `Result<T, ConfigError>`, producing `ConfigError::InvalidValue` on unrecognised input.

### `parse_timeframe()`

```rust
pub fn parse_timeframe(s: &str) -> Result<binance::KlinesInterval, ConfigError>
```

Maps a string name to a Binance kline interval:

| Input | Output |
|-------|--------|
| `"Sec1"` | `KlinesInterval::Sec1` |
| `"Min1"` | `KlinesInterval::Min1` |
| `"Min3"` | `KlinesInterval::Min3` |
| `"Min5"` | `KlinesInterval::Min5` |
| `"Min15"` | `KlinesInterval::Min15` |
| `"Min30"` | `KlinesInterval::Min30` |
| `"Hour1"` | `KlinesInterval::Hour1` |
| `"Hour2"` | `KlinesInterval::Hour2` |
| `"Hour4"` | `KlinesInterval::Hour4` |
| `"Hour6"` | `KlinesInterval::Hour6` |
| `"Hour8"` | `KlinesInterval::Hour8` |
| `"Hour12"` | `KlinesInterval::Hour12` |
| `"Day1"` | `KlinesInterval::Day1` |
| `"Day3"` | `KlinesInterval::Day3` |
| `"Week1"` | `KlinesInterval::Week1` |
| `"Month1"` | `KlinesInterval::Month1` |
| Anything else | `Err(ConfigError::InvalidValue(...))` |

### `parse_direction()`

```rust
pub fn parse_direction(s: &str) -> Result<common::Direction, ConfigError>
```

| Input | Output |
|-------|--------|
| `"Long"` | `Direction::Long` |
| `"Short"` | `Direction::Short` |
| Anything else | `Err(ConfigError::InvalidValue(...))` |

### `parse_risk_calculation_unit()`

```rust
pub fn parse_risk_calculation_unit(s: &str) -> Result<order::RiskCalculationUnit, ConfigError>
```

| Input | Output |
|-------|--------|
| `"Balance"` | `RiskCalculationUnit::Balance` |
| `"Margin"` | `RiskCalculationUnit::Margin` |
| Anything else | `Err(ConfigError::InvalidValue(...))` |

### `parse_smooth_engine()`

```rust
pub fn parse_smooth_engine(s: &str) -> Result<qtrade_indicators::average_true_range::SmoothEngine, ConfigError>
```

| Input | Output |
|-------|--------|
| `"SMA"` | `SmoothEngine::SMA` |
| `"SMMA"` | `SmoothEngine::SMMA` |
| `"EMA"` | `SmoothEngine::EMA` |
| `"RMA"` | `SmoothEngine::RMA` |
| `"WMA"` | `SmoothEngine::WMA` |
| Anything else | `Err(ConfigError::InvalidValue(...))` |

### `parse_protection_candle()`

```rust
pub fn parse_protection_candle(s: &str) -> Result<macd::ProtectionCandle, ConfigError>
```

| Input | Output |
|-------|--------|
| `"AnalyzedCandle"` | `ProtectionCandle::AnalyzedCandle` |
| `"EntryCandle"` | `ProtectionCandle::EntryCandle` |
| `"LastCandle"` | `ProtectionCandle::LastCandle` |
| Anything else | `Err(ConfigError::InvalidValue(...))` |

### `parse_same_entry_check_type()`

```rust
pub fn parse_same_entry_check_type(s: &str) -> Result<order::SameEntryCheckType, ConfigError>
```

Maps a string to the corresponding `SameEntryCheckType` variant. Accepts: `"Symbol"`, `"Exchange"`, `"Direction"`, `"OrderType"`, `"Status"`, `"EntryPrice"`, `"TpPrice"`, `"SlPrice"`, `"RiskRewardRatio"`, `"CreateTime"`, `"OpenTime"`, `"EntryCandleOpenTime"`, `"EntryCandleCloseTime"`, `"AnalyzedCandleOpenTime"`, `"AnalyzedCandleCloseTime"`, `"StrategyName"`, `"PositionReason"`, `"PositionNote"`. Anything else produces `Err(ConfigError::InvalidValue(...))`.

---

## Tests

The test suite covers:

| Test | What it validates |
|------|-------------------|
| `test_merge_tables_new_key` | New keys from overlay are added |
| `test_merge_tables_overwrite_key` | Existing keys are overwritten |
| `test_merge_tables_nested` | Nested table merge recurses correctly |
| `test_merge_tables_empty_overlay` | Empty overlay does not change base |
| `test_set_nested_single_segment` | Single-segment path sets a key |
| `test_set_nested_multi_segment` | Multi-segment path creates nested tables |
| `test_set_nested_empty_path` | Empty path is a no-op |
| `test_env_value_to_toml_integer` | `"42"` → `Value::Integer(42)` |
| `test_env_value_to_toml_float` | `"3.14"` → `Value::Float(3.14)` |
| `test_env_value_to_toml_boolean` | `"true"` → `Value::Bool(true)` |
| `test_env_value_to_toml_string` | `"hello world"` → `Value::String("hello world")` |
| `test_env_value_to_toml_array` | `'["a","b","c"]'` → `Value::Array([...])` |
| `test_init_tracing_default_level` | Default `LOG_LEVEL` is `INFO` when unset |
