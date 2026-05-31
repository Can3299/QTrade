# Contributing to QTrade

First off, thank you for considering contributing to QTrade. This project is a Rust-based cryptocurrency trading and testing system, and every contribution — whether a bug report, a feature request, a documentation improvement, or a pull request — is appreciated.

This document outlines the workflow, conventions, and standards we follow. Please read it before opening an issue or pull request.

---

## Table of Contents

- [Code of Conduct](#code-of-conduct)
- [Getting Started](#getting-started)
- [Development Workflow](#development-workflow)
- [CI Gate](#ci-gate)
- [Project Architecture](#project-architecture)
- [Coding Conventions](#coding-conventions)
- [Testing Guidelines](#testing-guidelines)
- [Configuration & Logging](#configuration--logging)
- [Documentation](#documentation)
- [Pull Request Process](#pull-request-process)
- [Issue Reporting](#issue-reporting)

---

## Code of Conduct

This project adheres to the [Contributor Covenant v2.1](https://www.contributor-covenant.org/version/2/1/code_of_conduct/). By participating, you are expected to uphold this code. Please report unacceptable behaviour to the project maintainers.

---

## Getting Started

### Prerequisites

- **Rust toolchain**: nightly (see `rust-toolchain.toml` — the project requires nightly features for benchmarks and edition 2024).
- **System dependencies**: `openssl`, `pkg-config`, and a C linker (usually `gcc` or `clang`). On Debian/Ubuntu:
  ```bash
  sudo apt install build-essential pkg-config libssl-dev
  ```
- **cargo-audit** (optional but recommended for local CI-gate verification):
  ```bash
  cargo install cargo-audit
  ```

### Setting Up

```bash
git clone <repository-url>
cd QTrade
cargo build                           # builds the entire workspace
```

## Development Workflow

1. **Fork and branch** — create a feature branch from `develop`. Use a descriptive name:
   ```
   git checkout -b feat/add-trailing-stop
   git checkout -b fix/zero-division-in-atr
   git checkout -b docs/update-readme
   ```

2. **Make changes** — follow the conventions below.

3. **Run the CI gate locally** (see [CI Gate](#ci-gate)).

4. **Commit** — write a concise, descriptive commit message.

5. **Push and open a pull request** against`develop`.

---

## CI Gate

Before committing or opening a pull request, run the full CI gate locally. The CI pipeline (`.github/workflows/rust-ci.yml`) enforces these exact checks:

```bash
cargo fmt --check
cargo clippy --all-targets --all-features -- -D warnings
cargo test --all-features
cargo bench --no-run --all-features   # compile-check only (benchmarks take time)
cargo audit                           # requires cargo-audit installed
```

> `cargo clippy` is run with `-D warnings`, meaning any clippy lint is treated as a hard error. Address all warnings before pushing.

---

## Coding Conventions

### Language & Toolchain

- **Edition 2024**, nightly channel (see `rust-toolchain.toml`).
- Run `cargo fmt` before every commit (CI enforces `cargo fmt --check`).
- All warnings are denied in CI. Keep clippy happy.

### Error Handling

Every layer defines its own error enum. Each error type implements `fmt::Display` and `std::error::Error`.

```rust
#[derive(Debug)]
pub enum MacdError {
    EmptyData,
    DifferentDataLength,
    ImproperData,
    ImproperSetting,
    NoEntry,
    BlockedByProtection,
    // ...
}

impl fmt::Display for MacdError { /* ... */ }
impl std::error::Error for MacdError {}
```

Lower-level errors are mapped into higher-level variants explicitly in match arms — we do not use `.map_err()` generically unless the mapping is trivial.

### Monetary Values

All financial quantities use `rust_decimal::Decimal` (with the `macros` feature). **Never use `f64` for prices, balances, PnL, or risk calculations.**

```rust
use rust_decimal::Decimal;
use rust_decimal_macros::dec;

let fee = dec!(0.001);
let entry_price = Decimal::from_f64(price).unwrap();
```

### Instrumentation

Public functions that perform meaningful work should be annotated with `#[tracing::instrument]`:

```rust
#[tracing::instrument(ret, level = "trace")]
pub fn parse_timeframe(s: &str) -> Result<KlinesInterval, ConfigError> { ... }
```

This generates automatic tracing spans with function arguments as fields.

### Async

Only the HTTP call to Binance is async. The backtest and strategy logic are entirely synchronous. The `S_Backtest` entrypoint uses `#[tokio::main]`. If you add new I/O-bound operations, use `reqwest` and `tokio`; do not introduce a different async runtime.

### Look-Ahead Bias Prevention

When implementing technical indicators that have a "look-back" window (e.g., Williams Fractals), recompute them incrementally on the rolling window as each candle is processed — do not compute on the full dataset upfront.

---

## Testing Guidelines

Tests exist in **7 of the 8 workspace crates**.
### Running Tests

```bash
cargo test --all-features                            # full suite
cargo test -p macd --features strategy_test          # macd (includes backtest tests)
cargo test -p order                                  # order
cargo test -p config                                 # config
cargo test -p common                                 # common
cargo test -p exit-code                              # exit-code
cargo test -p strategy                               # strategy
cargo test -p binance                                # binance
```

### Test Placement

- **Unit tests**: in a `#[cfg(test)] mod tests { ... }` block at the bottom of the crate's `lib.rs`.
- **Feature-gated tests**: in a nested `mod` behind `#[cfg(feature = "strategy_test")]` inside the `tests` module (see `macd` crate for the pattern).
- **Integration / end-to-end tests**: currently none. If you add some, place them in `tests/` at the crate root.

### Benchmarks

Benchmarks live in `benches/*.rs` at the crate root and use nightly-only `#![feature(test)]`:

```bash
cargo bench --no-run --all-features   # compile-check only during CI
cargo bench --all-features            # run locally
```

---

## Documentation

- **Inline docs**: use `///` doc comments on all public items. Include at least a one-sentence description.
- **The `doc/` directory** contains Markdown documents mirroring the crate structure. When adding a new crate or significant API surface, add or update the corresponding file under `doc/`.
- **README.md**: update if you change the build process, add dependencies, or alter the architecture.
- **CHANGELOG.md**: add an entry under `[Unreleased]` for any user-facing change (new feature, bug fix, breaking change). Follow [Keep a Changelog](https://keepachangelog.com/) conventions.
- **ROADMAP.md**: update if you change the project's planned direction.

### Commit Messages

Write commit messages in the imperative mood, with a concise summary line (≤72 characters) followed by a blank line and optional detail:

```
Add trailing-stop-loss activation threshold

Introduce a `trailing_activation` config field. Once the unrealized
PnL exceeds this threshold (in percent), the stop-loss begins trailing
the market price.
```

---

## Pull Request Process

1. Ensure your branch is up to date with the target branch (`develop`).
2. Run the full [CI gate](#ci-gate) locally and confirm all checks pass.
3. Open a pull request with a clear title and description. Reference any related issues.
4. The CI pipeline will re-run all checks automatically on the PR. All CI checks must pass before merging.
5. Maintainers will review your changes. Expect constructive feedback; it is not personal.
6. Once approved, a maintainer will merge your PR. You may be asked to squash commits if the history is noisy.

### PR Checklist

Before opening a PR, ask yourself:

- [ ] Does the code compile without warnings?
- [ ] Does `cargo clippy --all-targets --all-features -- -D warnings` pass?
- [ ] Does `cargo fmt --check` pass?
- [ ] Do all existing tests pass (`cargo test --all-features`)?
- [ ] Have I added tests for new functionality?
- [ ] Have I updated or added documentation (doc comments, `doc/`, `README.md`)?
- [ ] Have I checked for look-ahead bias?
- [ ] Have I updated `CHANGELOG.md` if the change is user-facing?

---

## Issue Reporting

- **Bug reports**: include the full error output, your configuration (sanitise API keys), the Rust version (`rustc --version`), and steps to reproduce.
- **Feature requests**: describe the problem you want to solve, not just the solution you have in mind. This helps the community explore better approaches.
- **Questions**: search existing issues and discussions before opening a new one.

---

## License

By contributing, you agree that your contributions will be licensed under the [GNU Affero General Public License v3.0](LICENSE) — the same license as the project.
