# `macd` — MACD Strategy

## Purpose

Implements the core MACD trading strategy: detecting entry signals from MACD histogram zero-crossings, applying configurable protection rules (trend, side, zero-line tolerance), and running a full backtest simulation against historical kline data.

## Feature Gates

| Feature | Effect |
|---------|--------|
| (default) | Exposes `MacdError`, `ProtectionCandle`, `EntryProtectionMacd`, `find_entry_macd()` |
| `strategy_test` | Also exposes `backtest_macd()` and its dependencies (indicator calculators, order functions) |

The `qtrade` binary enables `strategy_test`.

---

## Error Type

### `MacdError`

```rust
pub enum MacdError {
    EmptyData,
    DifferentDataLength,
    ImproperData,
    ImproperSetting,
    NoEntry,
    BlockedByProtection,
    BlockedByTrendProtection,
    BlockedBySideProtection,
    BlockedByZeroLineToleranceProtection,
    CalculationError,
}
```

| Variant | Condition |
|---------|-----------|
| `EmptyData` | Any input slice is empty |
| `DifferentDataLength` | Input slices have mismatched lengths |
| `ImproperData` | Underlying position error on improper data |
| `ImproperSetting` | Underlying indicator or position setting error |
| `NoEntry` | No MACD crossover signals detected |
| `BlockedByProtection` | All entries blocked by a combination of protections |
| `BlockedByTrendProtection` | All entries blocked by trend protection alone |
| `BlockedBySideProtection` | All entries blocked by side protection alone |
| `BlockedByZeroLineToleranceProtection` | All entries blocked by zero-line tolerance alone |
| `CalculationError` | Decimal conversion or data access failure |

Implements `Display` and `std::error::Error`.

---

## Enums

### `ProtectionCandle`

```rust
pub enum ProtectionCandle {
    AnalyzedCandle,   // use the candle where the crossover was detected
    EntryCandle,      // use the last candle (same as LastCandle)
    LastCandle,       // use the most recent candle in chart_data
}
```

Determines which candle's MACD and Supertrend values are used for protection checks. `EntryCandle` and `LastCandle` both map to the final candle in the data slice.

---

## Structs

### `EntryProtectionMacd`

Configuration for the MACD entry protection gates.

```rust
pub struct EntryProtectionMacd {
    pub risk_reward_radio_percentage: [Decimal; 2],    // [risk%, reward%] e.g. [1.0, 2.0]
    pub use_protection_rules: bool,                    // master toggle for all protection gates
    pub protection_candle: ProtectionCandle,           // which candle's indicator values to read for protection checks
    pub trend_protection: bool,                        // prevents entry against the dominant Supertrend direction
    pub side_protection: bool,                         // prevents entry when MACD lines are on the "wrong" side of zero
    pub zero_line_tolerance_protection: Option<f64>,   // prevents entry when MACD lines are within tolerance of zero
}
```

**Field rationale:**

| Field | Rationale |
|-------|-----------|
| `trend_protection` | Prevents entry in a direction opposite to the Supertrend. If Supertrend is `Up`, only Long entries pass; if `Down`, only Short entries pass. This aligns entries with the broader trend. |
| `side_protection` | Prevents entry when the MACD line and signal line are already on the same side of zero as the entry direction. For Long entries: blocks if either line is above zero (meaning the crossover is happening above zero — less reliable). For Short entries: blocks if either line is below zero. The goal is to catch crossovers that return *from* the opposite side of zero. |
| `zero_line_tolerance_protection` | When `Some(tolerance)`, blocks entry if `\|macd_line\|` or `\|signal_line\|` is within `tolerance` of zero. Prevents entries when the MACD lines are too close to zero, where noise is more likely to cause whipsaws. Use `Some(0.0)` to block only exact-zero cases, or `None` to disable. |

---

## Functions

### `find_entry_macd()`

```rust
pub fn find_entry_macd(
    chart_data: &[Kline],
    macd_data: &[MacdData],
    supertrend_data: &[SupertrendData],
    fractal_data: &[WFData],
    first_entry: &Option<Position>,
    setting: &EntryProtectionMacd,
) -> Result<Vec<Position>, MacdError>
```

Detects MACD entry signals by scanning candles in **reverse chronological order** (from most recent backward) and checking for histogram zero-crossings.

**Signal detection (lines 186–193):**

```
For i from (len-1) down to 1:
  if macd[i].histogram > 0 AND macd[i-1].histogram < 0 →
    LONG signal (crossover from negative to positive)
  if macd[i].histogram < 0 AND macd[i-1].histogram > 0 →
    SHORT signal (crossover from positive to negative)
```

**Protection gates (applied when `setting.use_protection_rules` is true):**

1. **Trend protection** (`setting.trend_protection`):
   - If Supertrend is `Up`, only allow Long entries. If `Down`, only allow Short.
   - Uses `check_trend` from the selected `protection_candle`.

2. **Side protection** (`setting.side_protection`):
   - For Long signals: block if either `macd_line > 0` or `signal_line > 0`.
   - For Short signals: block if either `macd_line < 0` or `signal_line < 0`.
   - Rationale: prefer entries where the MACD lines are "crossing back" from the opposite side of zero.

3. **Zero-line tolerance** (`setting.zero_line_tolerance_protection`):
   - If both `|macd_line|` and `|signal_line|` are within tolerance of zero, block the entry.
   - Uses the `let...if` Rust feature (let-chain): only active when `Some(tolerance)`.

**Position creation (closure `create_position`, lines 117–177):**

```rust
let entry = Position {
    id: Uuid::new_v4().to_string(),
    direction,                          // Long or Short
    order_type: OrderType::Market,
    status: PositionResult::Pending,
    entry_price: last_candle_open,      // uses the most recent candle's open price
    risk_reward_ratio: Some([risk%/100, reward%/100]),
    create_time: last_candle.open_time,
    entry_candle: Some(*last_candle),
    analyzed_candle: Some(*analyzed_candle),
    strategy_name: "S_MACD".to_string(),
    ..Default::default()
};
```

**SL price assignment (lines 142–158):** Scans backward from the current index to find the most recent fractal:
- Long: uses `fractal_low` → `sl_price = chart[sl_index].low`
- Short: uses `fractal_high` → `sl_price = chart[sl_index].high`

**TP price calculation (lines 161–174):**
```
amount = |entry_price - sl_price|
Long:  tp = entry_price + amount * (reward_Percentage / 100)
Short: tp = entry_price - amount * (reward_Percentage / 100)
```

**First-entry break (lines 259–276):** If a previous `first_entry` matches (same analyzed candle, direction, and strategy name), scanning stops. This prevents re-creating the same entry in subsequent backtest iterations.

**Returns:** `Ok(Vec<Position>)` — new positions found (reversed back to chronological order), or one of the `MacdError` variants indicating why no entries were produced. The error distinguishes between "no signal found" (`NoEntry`) and "signal found but blocked" (`BlockedBy*`), which helps the backtest decide whether to `continue` or abort.

```rust
let result = find_entry_macd(
    &chart_data,
    &macd_data,
    &supertrend_data,
    &fractal_data,
    &first_entry,
    &entry_protection,
);
```

---

### `backtest_macd()` (gated by `strategy_test`)

```rust
pub fn backtest_macd(
    chart_data: &[Kline],
    setting_wf: &SettingWf,
    setting_atr: &SettingAtr,
    setting_supertrend: &SettingSupertrend,
    setting_imacd: &SettingMacd,
    setting_macd: &EntryProtectionMacd,
    setting_order: &EntryProtectionOrder,
    account_status: &AccountStatus,
    symbol: &str,
) -> Result<Positions, MacdError>
```

Runs the complete backtest simulation over historical data.

**Pre-computation phase (lines 333–432):**

Before iterating candles, computes these indicators on the **full** dataset:
- `median_price_data` — from `calculate_median_price(high, low)`
- `atr_data` — from `calculate_atr(close, high, low, setting_atr)`. On `ImproperDataLength`, pads with zeros.
- `supertrend_data` — from `calculate_supertrend(close, median, atr, setting_supertrend)`
- `macd_data` — from `calculate_macd(close, setting_imacd)`. On `ImproperDataLength`, pads with zero `MacdData` entries.

**Per-candle iteration (lines 442–590):**

```rust
for (i, new_candle) in chart_data.iter().enumerate() {
    backtest_chart_data.push(*new_candle);   // grow incrementally
```

On each iteration:

1. **Compute Williams Fractals** on incremental `backtest_chart_data` (lines 457–475):
   - This is the **critical look-ahead bias prevention step**. By computing fractals on only the data seen so far, we avoid using future candle information.
   - On `ImproperDataLength` (insufficient candles for the fractal factor), `continue` to the next candle.

2. **Find new entries** via `find_entry_macd()` (lines 478–529):
   - Passes `backtest_chart_data`, `macd_data[..=i]`, `supertrend_data[..=i]`, and `fractal_data`.
   - Errors like `NoEntry`, `BlockedBy*` → `continue`. Fatal errors → `return Err`.

3. **Set position metadata** (lines 531–561):
   - `symbol`, `exchange`, `leverage`, `quantity`.
   - Quantity calculation:
     ```
     risk_unit = balance if risk_calculation_unit == Balance else margin
     if sl_price exists:
       price_diff = |entry - sl|
       qty = (risk_unit * risk_pct) / price_diff
     else:
       qty = risk_unit / entry_price
     ```

4. **Open positions** via `open_position()` (lines 563–578):
   - Validates entries against protection rules.
   - Updates `positions.active_positions`.

5. **Check active positions** via `check_position()` (lines 581–589):
   - Checks TP/SL hits for all active positions against the current `backtest_chart_data`.
   - Moves closed positions to `deactive_positions`.

**Returns:** `Positions` with all active and deactive positions accumulated during the simulation.

**Error handling patterns in backtest:**

| `IndicatorError` in sub-computation | `MacdError` mapping | Backtest behavior |
|-------------------------------------|---------------------|-------------------|
| `EmptyData` | `MacdError::EmptyData` | Abort (return) |
| `DifferentDataLength` | `MacdError::DifferentDataLength` | Abort (return) |
| `ImproperDataLength` | Depends on indicator | ATR/MACD: pad with zeros; Fractals: `continue` |
| `ImproperSetting` | `MacdError::ImproperSetting` | Abort (return) |

```rust
// Called from S_Backtest.rs:
let positions = macd::backtest_macd(
    &chart_data,
    &setting_wf,
    &setting_atr,
    &setting_supertrend,
    &setting_imacd,
    &setting_macd,
    &setting_order,
    &account_status,
    symbol,
)?;
```

---

## Tests

### `find_entry_macd` tests

| Test | What it validates |
|------|-------------------|
| `test_find_entry_macd_long_signal` | Histogram crosses from negative to positive → Long entry |
| `test_find_entry_macd_short_signal` | Histogram crosses from positive to negative → Short entry |
| `test_find_entry_macd_no_signal` | Flat histogram → `NoEntry` |
| `test_find_entry_macd_empty_data` | All empty slices → `EmptyData` |
| `test_find_entry_macd_length_mismatch` | `macd_data` shorter than chart → `DifferentDataLength` |
| `test_find_entry_macd_trend_protection` | Long signal with Down trend → `BlockedByTrendProtection` |
| `test_find_entry_macd_side_protection` | Long signal with both MACD lines above zero → `BlockedBySideProtection` |
| `test_find_entry_macd_first_entry_break` | Matching `first_entry` stops further scanning |

### `backtest_macd` tests (`#[cfg(feature = "strategy_test")]`)

| Test | What it validates |
|------|-------------------|
| `test_backtest_macd_synthetic_data` | Full backtest on 50 synthetic candles produces valid results |
| `test_backtest_macd_empty_chart` | Empty chart → `EmptyData` |
