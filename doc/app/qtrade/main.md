# `main.rs` — Application Entry (Empty)

## Purpose

Empty placeholder. The crate's `Cargo.toml` uses `autobins = true`, which discovers `src/bin/S_Backtest.rs`, `src/bin/S_Futuretest.rs`, and `src/bin/S_Real.rs` as separate binaries. Each binary has its own `fn main()`.

```rust
fn main() {}
```

The `src/main.rs` file exists only because Cargo expects a `main.rs` for non-binary-crate packages when `autobins` is used. It is never invoked.
