# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [1.0.0] — 2026-05-30

### Added

- **MACD trading strategy** (`libs/analyse/strategy/macd`) — entry detection via MACD histogram zero-crossings with three protection gates (trend, side, zero-line tolerance) and fractal-based stop-loss placement.
- **Full backtest engine** — `backtest_macd()` with per-candle indicator computation, position opening, and TP/SL checking (`strategy_test` feature gate).
- **Binance REST client** (`libs/exchange/binance`) — async kline data fetching (`get_binance_klines_spot()`) supporting 16 intervals from 1 second to 1 month.
- **Position management system** (`libs/order`) — 28-field `Position` struct, dual `Positions` queues (active/deactive), two-phase validation (`open_position`), TP/SL monitoring (`check_position`), aggregate statistics (`get_positions_status`).
- **3-tier configuration** (`libs/config`) — embedded TOML defaults, optional file override (`QTRADE_CONFIG_PATH`), environment variable overrides (`QTRADE__SECTION__KEY`), plus tracing initialization with `LOG_LEVEL`.
- **Strategy enum** (`libs/analyse/strategy/strategy`) — extensible `Strategy` enum (initial `Macd` variant).
- **Shared domain types** (`libs/exchange/common`) — `Kline`, `Direction` (Long/Short), `PositionResult` (7 states), `Exchange` (PaperTrading/Binance), `OrderType` (7 variants), all with Serde support.
- **Exit code constants** (`libs/exit-code`) — `SUCCESSFUL` (0) and `USER_INPUT` (1).
- **CLI binary `S_Backtest`** — orchestrates config loading → data fetch → backtest → summary output.
- **Docker deployment** — multi-stage `Dockerfile` (rust:nightly-slim → debian:bookworm-slim) with `docker-compose` profiles for backtest, real, and futuretest modes.
- **CI pipeline** (GitHub Actions) — `cargo fmt --check`, `cargo clippy -- -D warnings`, `cargo test --all-features`, `cargo bench --no-run`, `cargo audit`.
- **Comprehensive documentation** — `doc/` tree (13 markdown files), `CONTRIBUTING.md`, `ROADMAP.md`, `README.md`.
- **Unit tests** — ~61 tests across 6 crates (`macd`, `strategy`, `common`, `binance`, `order`, `config`, `exit-code`).
- **Benchmarks** — 16 criterion benchmarks across 3 crates (`macd`, `binance`, `order`).
- **C++23 project** (`app/qtrade-cpp`) — legacy MACD strategy implementation (no longer maintained).
- **PineScript indicators** (`app/tradingview/`) — TradingView-compatible MACD scripts.

### Changed

- **Externalized indicators** — all technical indicators (MACD, Supertrend, ATR, Williams Fractals, Median Price) extracted to published `qtrade-indicators = "0.1.0"` crate, pulled in via feature gates.
- **Error handling overhaul** — migrated from process exits to `Result`-based error propagation across all crates; added typed error enums (`MacdError`, `PositionError`, `BinanceError`, `ConfigError`, `KlineError`).
- **Config consolidation** — moved all string-to-enum parsing (`parse_timeframe`, `parse_direction`, etc.) from binary into `config` crate for reusability.
- **Look-ahead bias elimination** — Williams Fractals computed incrementally per-candle in the backtest loop rather than pre-computed on full data.
- **Workspace restructuring** — reorganized from monolithic layout to 8-member Cargo workspace with `resolver = "2"`.
- **Position fields made optional** — various position timestamps and candle payload fields changed to `Option` for flexibility.
- **Logging migration** — replaced ad-hoc prints with structured `tracing`/`tracing-subscriber` across all crates.

### Fixed

- **Integer-to-float arithmetic** — corrected division operations in moving average calculations to prevent truncation.
- **Look-ahead bias in backtest** — Williams Fractals no longer peek at future candles during position entry analysis.
- **Typos and naming inconsistencies** — corrected across codebase and documentation.
- **Script normalization** — unified script naming conventions in `scripts/`.

### Removed

- **Legacy indicator implementations** — internal indicator code superseded by external `qtrade-indicators` crate.
- **`get-financial-news`** — extracted to external repository.
- **Obsolete workspace members** — pruned unused entries from workspace member list.

### Security

- **Credential isolation** — no secrets, API keys, or credentials embedded in code or configuration.
- **Dependency auditing** — `cargo audit` integrated into CI pipeline.
- **No `unsafe` code** — entire workspace is pure safe Rust.
