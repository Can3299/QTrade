# `order` — Position Lifecycle Management

## Purpose

Manages the lifecycle of trading positions: creation (`open_position`), monitoring (`check_position` for TP/SL hits), and aggregation statistics (`get_positions_status`). Uses `rust_decimal::Decimal` for all monetary values to avoid floating-point accumulation errors.

---

## Error Type

### `PositionError`

```rust
pub enum PositionError {
    EmptyData,
    ImproperData,
    ImproperSetting,
    NoEntry,
}
```

| Variant | Condition |
|---------|-----------|
| `EmptyData` | Empty chart data or entry list |
| `ImproperData` | One or more entries failed validation checks |
| `ImproperSetting` | Invalid configuration (e.g. step_size = 0) |
| `NoEntry` | All entries rejected but no validation errors |

Implements `Display` and `std::error::Error`.

---

## Supporting Enums

### `RiskCalculationUnit`

```rust
pub enum RiskCalculationUnit {
    Balance,
    Margin,
}
```

Determines which account value is used for position sizing.

### `SameEntryCheckType`

Controls which fields are compared when deduplicating entries.

```rust
pub enum SameEntryCheckType {
    Symbol, Exchange, Direction, OrderType, Status,
    EntryPrice, TpPrice, SlPrice, RiskRewardRatio,
    CreateTime, OpenTime,
    EntryCandleOpenTime, EntryCandleCloseTime,
    AnalyzedCandleOpenTime, AnalyzedCandleCloseTime,
    StrategyName, PositionReason, PositionNote,
}
```

16 variants total — every `Position` field that can reasonably identify a duplicate.

---

## Structs

### `PositionFees`

```rust
#[derive(Debug, Clone, Copy, Default, PartialEq)]
pub struct PositionFees {
    pub entry_fee: Decimal,
    pub exit_fee: Decimal,
    pub funding_fee: Option<Decimal>,
}
```

### `Position`

The primary data structure representing a single trade.

```rust
#[derive(Debug, Clone, Default, PartialEq)]
pub struct Position {
    // Identifying Information
    pub id: String,                          // UUID v4
    pub symbol: String,                      // e.g. "BTCUSDT"
    pub exchange: Exchange,                  // e.g. PaperTrading / Binance
    pub direction: Direction,                // Long / Short
    pub order_type: OrderType,               // Market (default)
    pub status: PositionResult,              // Pending → Open → Tp/Sl/...

    // Financial Values
    pub leverage: u32,
    pub quantity: Option<Decimal>,           // Position size
    pub entry_price: Decimal,
    pub tp_price: Option<Decimal>,           // Take-profit price
    pub sl_price: Option<Decimal>,           // Stop-loss price
    pub exit_price: Option<Decimal>,         // Actual exit price

    // Risk and PnL
    pub fees: PositionFees,
    pub risk_reward_ratio: Option<[Decimal; 2]>,  // [risk%, reward%] e.g. [1.0, 2.0]
    pub realized_pnl: Decimal,
    pub unrealized_pnl: Decimal,

    // Timestamps
    pub create_time: u64,
    pub open_time: Option<u64>,
    pub close_time: Option<u64>,

    // Data Payload (snapshots of relevant candles)
    pub entry_candle: Option<Kline>,
    pub analyzed_candle: Option<Kline>,
    pub exit_candle: Option<Kline>,

    // Metadata
    pub strategy_name: String,
    pub position_reason: String,
    pub position_note: String,
}
```

**Field invariants:**
- `id` is set to a UUID v4 string at creation time in `find_entry_macd`.
- For Long: `sl < entry < tp`. For Short: `tp < entry < sl`. This is validated in `open_position`.
- `quantity` is `None` until the position is opened (set during `open_position` or `backtest_macd`).

### `Positions`

```rust
pub struct Positions {
    pub active_positions: VecDeque<Position>,
    pub deactive_positions: VecDeque<Position>,
}
```

Uses `VecDeque` to allow efficient front-pop during `check_position` iteration.

### `AccountStatus`

```rust
pub struct AccountStatus {
    pub balance: Decimal,
    pub margin: Decimal,
    pub quantity_step_size: Decimal,
    pub insufficient_full_margin: bool,
    pub risk_calculation_unit: RiskCalculationUnit,
}
```

### `EntryProtectionOrder`

Configuration for order-opening validation gates.

```rust
pub struct EntryProtectionOrder {
    pub use_protection_rules: bool,
    pub check_input_entry: bool,
    pub check_position: bool,
    pub block_non_tp_entry: bool,
    pub block_non_sl_entry: bool,
    pub suitable_position_direction: Option<[Direction; 2]>,
    pub same_entry_check: Option<Vec<SameEntryCheckType>>,
    pub past_entry_protection: Option<usize>,
}
```

### `PositionsStatus`

Aggregated statistics across all positions (active and deactive).

```rust
pub struct PositionsStatus {
    pub number_of_positions: usize,
    pub number_of_active_positions: usize,
    pub number_of_deactive_positions: usize,
    pub total_quantity: Decimal,
    pub total_profit: Decimal,
    pub total_loss: Decimal,
    // ... per-status counts (pending, open, tp, sl, close, fail, ...)
    pub total_winrate: Decimal,
    // max/min per-position metrics:
    pub one_time_max_quantity: Decimal,
    pub one_time_min_quantity: Decimal,
    // ... max/min profit, loss, risk_reward_ratio
    // ... average metrics
}
```

---

## Functions

### `open_position()`

```rust
pub fn open_position(
    chart_data: &[Kline],
    new_entry: &[Position],
    setting: &EntryProtectionOrder,
    account_info: &AccountStatus,
) -> Result<Vec<Position>, PositionError>
```

Validates and opens new positions.

**Preconditions:**
- `chart_data` and `new_entry` must not be empty, else `PositionError::EmptyData`.
- If `setting.use_protection_rules` is `false`, all entries pass through directly (cloned).

**Phase 1 — Input Entry Check** (`setting.check_input_entry`):

For each entry:
1. If `id` is empty, generates a new UUID.
2. If `symbol` is empty → skip (sets `ImproperData`).
3. If `status != Pending` → skip.
4. **Margin check:** if `quantity * entry_price > margin`, recalculates quantity using:
   ```
   qty = (risk_unit * risk_ratio[0]) / |entry - sl|
   ```
   Where `risk_unit` is either `balance` or `margin` based on `risk_calculation_unit`.
   If SL is `None` → skip.
5. Applies `quantity_step_size` rounding:
   ```
   qty = floor(qty / step_size) * step_size
   ```

**Phase 2 — Position Check** (`setting.check_position`):

Retains only entries that pass all enabled checks:
- `block_non_tp_entry` — requires `tp_price.is_some()`
- `block_non_sl_entry` — requires `sl_price.is_some()`
- **Price validity** — verifies Long: `entry < tp && entry > sl`, Short: `entry > tp && entry < sl`
- `suitable_position_direction` — entry direction must be in the allowed set
- `past_entry_protection` — the `analyzed_candle.open_time` must exist within the last `N` candles of `chart_data`
- `quantity` and `risk_reward_ratio` must be `Some`
- **Dedup** via `same_entry_check`: pairwise comparison using `is_same_entry()` — removes duplicates

**Returns:** `Ok(Vec<Position>)` with validated positions, or one of `EmptyData`, `ImproperData`, `NoEntry`.

---

### `check_position()`

```rust
pub fn check_position(
    positions: &mut Positions,
    chart_data: &[Kline],
) -> Result<Vec<Position>, PositionError>
```

Iterates active positions and checks whether TP or SL is hit for each candle after the entry candle.

**Algorithm per position:**
1. Find `start_idx` in `chart_data` matching `entry_candle.open_time`.
2. For each candle from `start_idx` onward:
   - Compute `unrealized_pnl` = `(close - entry) * qty` for Long, `(entry - close) * qty` for Short.
   - Check TP hit: Long `high >= tp`, Short `low <= tp`.
   - Check SL hit: Long `low <= sl`, Short `high >= sl`.
   - If both hit → `CloseFail`. If only TP → `Tp`. If only SL → `Sl`.
   - On hit: set `status`, `close_time`, `exit_price`, `exit_candle`, `realized_pnl`, reset `unrealized_pnl` to zero, move to `deactive_positions`.
3. Positions that never hit remain in `active_positions`.

**TP/SL detection logic:**

| Direction | TP hit condition | SL hit condition |
|-----------|-----------------|------------------|
| Long | `candle.high >= tp` | `candle.low <= sl` |
| Short | `candle.low <= tp` | `candle.high >= sl` |

**Returns:** `Vec<Position>` of newly closed positions, or `PositionError::EmptyData` if no active positions or chart data is empty, `PositionError::ImproperData` if a candle contains an invalid price (f64 → Decimal conversion failure).

---

### `get_positions_status()`

```rust
pub fn get_positions_status(positions: &Positions) -> PositionsStatus
```

Computes aggregate statistics over all positions.

**Metrics computed:**
- Counts by status (`pending`, `open`, `tp`, `sl`, `close`, `fail`, `openfail`, `closefail`)
- `total_quantity`, `total_profit`, `total_loss`
- Per-position max/min for quantity, profit, loss, risk/reward
- `average_quantity`, `average_profit`, `average_loss`, `average_risk_reward_ratio`
- `total_winrate` = `(tp_count / total_positions) * 100`

Returns `PositionsStatus::default()` (all zeros) when there are no positions.

---

### `is_same_entry()`

```rust
fn is_same_entry(p: &Position, check_pos: &Position, check_types: &[SameEntryCheckType]) -> bool
```

Returns `true` if all specified `check_types` fields match between two positions. Candle-time fields handle both-`None` as a match, and `Some`/`None` mismatch as non-match.

---

## Tests

| Test | What it validates |
|------|-------------------|
| `test_is_same_entry_symbol_match` | Symbol field matches |
| `test_is_same_entry_symbol_mismatch` | Symbol mismatch |
| `test_is_same_entry_direction_mismatch` | Direction mismatch |
| `test_is_same_entry_all_match` | Multiple fields all match |
| `test_is_same_entry_entry_candle_open_time` | Candle open time match |
| `test_is_same_entry_entry_candle_open_time_mismatch` | Candle open time mismatch |
| `test_is_same_entry_both_none_candle` | Both candle fields `None` → match |
| `test_open_position_valid_entry` | Valid entry opens successfully |
| `test_open_position_empty_data` | Empty chart/entries → `EmptyData` |
| `test_open_position_block_non_tp_entry` | Position without TP blocked when `block_non_tp_entry` is true |
| `test_open_position_block_non_sl_entry` | Position without SL blocked |
| `test_open_position_quantity_step_size` | Quantity rounded to step size multiple |
| `test_open_position_same_entry_dedup` | Duplicate entries removed via `same_entry_check` |
| `test_open_position_direction_filter` | Direction filter rejects wrong direction |
| `test_check_position_tp_hit_long` | Long TP hit correctly detected |
| `test_check_position_sl_hit_long` | Long SL hit correctly detected |
| `test_check_position_no_hit_stays_active` | No TP/SL → position remains active |
| `test_check_position_empty_data` | Empty data → `EmptyData` |
| `test_check_position_unrealized_pnl_long` | Unrealized PnL computed correctly for Long |
| `test_check_position_short_sl_hit` | Short SL hit correctly detected |
| `test_check_position_both_tp_sl` | Both TP and SL hit → `CloseFail` |
| `test_get_positions_status_empty` | Empty positions → all zeros |
| `test_get_positions_status_mixed` | Mixed TP/SL → correct counts, winrate = 50% |
| `test_get_positions_status_active_count` | Active/deactive counts correct |
| `test_get_positions_status_max_min_aggregation` | Max/min profit aggregation correct |
