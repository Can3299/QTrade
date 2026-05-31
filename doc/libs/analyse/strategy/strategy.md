# `strategy` — Strategy Enum

## Purpose

Defines the `Strategy` enum, a top-level identifier for available trading strategies. Currently contains a single variant (`Macd`) and serves as a placeholder for future strategies.

---

## Enum

### `Strategy`

```rust
pub enum Strategy {
    Macd,
}
```

The `Display` impl produces `"MACD"`.

**Usage:**

```rust
use strategy::Strategy;

let s = Strategy::Macd;
assert_eq!(s.to_string(), "MACD");
```

---

## Tests

- `test_strategy_display_macd` — asserts `Strategy::Macd` displays as `"MACD"`
