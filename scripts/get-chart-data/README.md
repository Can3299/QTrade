# Get-Chart-Data

A Rust CLI tool for fetching cryptocurrency candlestick (kline) data from the **Binance Spot** exchange.

## Overview

`get-chart-data` retrieves historical kline/candlestick data from the Binance API and outputs it as JSON. It supports flexible filtering by trading pair, timeframe, data amount, and time range.

## Usage

```bash
get-chart-data \
  -E <symbol> \
  -T <timeframe> \
  [-DA <count>] \
  [-ST <timestamp_ms> -ET <timestamp_ms>] \
  [--format <Simple|Detailed> <Normal|Extended>] \
  [--js-format <Normal|Pretty>] \
  [--file-path <path>] \
  [-h]
```

### Required Parameters

| Flag | Description |
|------|-------------|
| `-E` / `--exchange` | Trading pair symbol (e.g. `BTCUSDT`, `ETHUSDT`) |
| `-T` / `--timeframe` | Kline interval (see supported values below) |
| `-DA` / `--data-amount` | Number of klines to fetch **OR** |
| `-ST` / `--start-time` + `-ET` / `--end-time` | Time range as millisecond timestamps |

### Optional Parameters

| Flag | Description |
|------|-------------|
| `--format` | Output format: `<Simple\|Detailed> <Normal\|Extended>` |
| `--js-format` | JSON formatting: `Normal` (compact) or `Pretty` (indented, default) |
| `--file-path` | Path to save output to a file |
| `-h` / `--help` | Display help information |

### Supported Timeframes

`1s`, `1m`, `3m`, `5m`, `15m`, `30m`, `1h`, `2h`, `4h`, `6h`, `8h`, `12h`, `1d`, `3d`, `1w`, `1M`

### Environment

- `LOG_LEVEL` - Set logging level (`OFF`, `TRACE`, `DEBUG`, `INFO`, `WARN`, `ERROR`; default: `INFO`)

## Project Structure

```
Get-Chart-Data/
├── app/                          # CLI binary
│   ├── Cargo.toml
│   └── src/main.rs
├── packages/
│   ├── time/                     # Custom timestamp conversion utilities
│   │   └── src/lib.rs
│   └── analyse/incicator/
│       └── killzone/             # Technical indicator stub
│           └── src/lib.rs
├── Cargo.toml                    # Workspace root
├── Cargo.lock
└── LICENSE
```

## License

Apache 2.0 — see [LICENSE](LICENSE).
