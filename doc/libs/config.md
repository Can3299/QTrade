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
}
```

| Variant | Condition |
|---------|-----------|
| `NotFound(path)` | The file at the given path does not exist or cannot be read |
| `Parse(msg)` | TOML syntax error or deserialization mismatch |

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
