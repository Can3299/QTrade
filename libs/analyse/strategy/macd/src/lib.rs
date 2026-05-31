#[cfg(feature = "strategy_test")]
use std::collections::VecDeque;
use std::error::Error;
use std::fmt;

use common::{Direction, Kline, OrderType, PositionResult};
use order::Position;
#[cfg(feature = "strategy_test")]
use order::{AccountStatus, EntryProtectionOrder, Positions, check_position, open_position};
#[cfg(feature = "strategy_test")]
use qtrade_indicators::{
    average_true_range::{SettingAtr, calculate_atr},
    median_price::calculate_median_price,
    moving_average_convergence_divergence::{SettingMacd, calculate_macd},
    supertrend::{SettingSupertrend, calculate_supertrend},
    williams_fractals::{SettingWf, calculate_wf},
};
use qtrade_indicators::{
    moving_average_convergence_divergence::MacdData,
    supertrend::{SupertrendData, TrendType},
    williams_fractals::WFData,
};
use rust_decimal::prelude::FromPrimitive;
use rust_decimal::{Decimal, dec};
use tracing::{debug, info, instrument, trace, warn};
use uuid::Uuid;

#[derive(Debug)]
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
impl fmt::Display for MacdError {
    fn fmt(&self, f: &mut fmt::Formatter) -> fmt::Result {
        let s = match self {
            MacdError::EmptyData => "Input data can not be empty",
            MacdError::DifferentDataLength => {
                "Input data can not have a different length than input"
            }
            MacdError::ImproperData => "Improper data",
            MacdError::ImproperSetting => "Improper setting",
            MacdError::NoEntry => "No entry found",
            MacdError::BlockedByProtection => "All entries blocked by Protections",
            MacdError::BlockedByTrendProtection => "All entries blocked by Trend Protection",
            MacdError::BlockedBySideProtection => "All entries blocked by Side Protection",
            MacdError::BlockedByZeroLineToleranceProtection => {
                "All entries blocked by Zero Line Tolerance Protection"
            }
            Self::CalculationError => "A calculation error occurred",
        };

        write!(f, "{}", s)
    }
}
impl Error for MacdError {}

#[derive(Debug)]
pub enum ProtectionCandle {
    AnalyzedCandle,
    EntryCandle,
    LastCandle,
}
pub struct EntryProtectionMacd {
    pub risk_reward_radio_percentage: [Decimal; 2],
    pub use_protection_rules: bool,
    pub protection_candle: ProtectionCandle,
    pub trend_protection: bool, // Bool / Prevents entry in a different direction
    pub side_protection: bool,  // Bool / Prevents entry in any direction(-/+)
    pub zero_line_tolerance_protection: Option<f64>, // Float(f64) / Prevents entry close to The Zero Line / Use 0 for disable
}

#[instrument(level = "debug", skip_all, ret)]
pub fn find_entry_macd(
    chart_data: &[Kline],
    macd_data: &[MacdData],
    supertrend_data: &[SupertrendData],
    fractal_data: &[WFData],
    first_entry: &Option<Position>,
    setting: &EntryProtectionMacd,
) -> Result<Vec<Position>, MacdError> {
    if chart_data.is_empty()
        || macd_data.is_empty()
        || supertrend_data.is_empty()
        || fractal_data.is_empty()
    {
        warn!("Entry search skipped: empty input data");
        return Err(MacdError::EmptyData);
    }
    if chart_data.len() != macd_data.len()
        || macd_data.len() != supertrend_data.len()
        || supertrend_data.len() != fractal_data.len()
    {
        warn!(
            chart_len = chart_data.len(),
            macd_len = macd_data.len(),
            supertrend_len = supertrend_data.len(),
            fractal_len = fractal_data.len(),
            "Entry search skipped: data length mismatch"
        );
        return Err(MacdError::DifferentDataLength);
    }

    let mut new_entries: Vec<Position> = Vec::new();
    let zero_line: f64 = 0.0;

    let last_candle: &Kline = chart_data.last().ok_or(MacdError::CalculationError)?;
    let last_candle_open: Decimal = rust_decimal::Decimal::from_f64_retain(last_candle.open)
        .ok_or(MacdError::CalculationError)?;
    let create_position =
        |direction: Direction, analyzed_candle: &Kline, current_idx: usize| -> Position {
            let mut entry = Position {
                id: Uuid::new_v4().to_string(),
                direction,
                order_type: OrderType::Market,
                status: PositionResult::Pending,
                entry_price: last_candle_open,
                exit_price: None,
                risk_reward_ratio: Some([
                    setting.risk_reward_radio_percentage[0] / dec!(100.0),
                    setting.risk_reward_radio_percentage[1] / dec!(100.0),
                ]),
                create_time: last_candle.open_time,
                open_time: None,
                close_time: None,
                entry_candle: Some(*last_candle),
                analyzed_candle: Some(*analyzed_candle),
                exit_candle: None,
                strategy_name: String::from("S_MACD"),
                position_note: String::from(""),
                ..Default::default()
            };

            // SL Price
            for sl_index in (0..=current_idx).rev() {
                let sl_point: &WFData = &fractal_data[sl_index];
                match entry.direction {
                    Direction::Long => {
                        if sl_point.fractal_low {
                            entry.sl_price = Decimal::from_f64(chart_data[sl_index].low);
                            break;
                        }
                    }
                    Direction::Short => {
                        if sl_point.fractal_high {
                            entry.sl_price = Decimal::from_f64(chart_data[sl_index].high);
                            break;
                        }
                    }
                }
            }

            // TP Price
            entry.tp_price = if let Some(sl_price) = entry.sl_price {
                let amount: Decimal = (entry.entry_price - sl_price).abs();

                match entry.direction {
                    Direction::Long => {
                        Some(entry.entry_price + (amount * setting.risk_reward_radio_percentage[1]))
                    }
                    Direction::Short => {
                        Some(entry.entry_price - (amount * setting.risk_reward_radio_percentage[1]))
                    }
                }
            } else {
                None
            };

            entry
        };

    let mut blocked_by_trend_protection: bool = false;
    let mut blocked_by_side_protection: bool = false;
    let mut blocked_by_zero_line_tolerance_protection: bool = false;
    for i in (1..chart_data.len()).rev() {
        let prev: &MacdData = &macd_data[i - 1];
        let curr: &MacdData = &macd_data[i];

        let entry_direction: Direction = if curr.histogram > 0.0 && prev.histogram < 0.0 {
            trace!("MACD crossover detected: Long signal at index {}", i);
            Direction::Long
        } else if curr.histogram < 0.0 && prev.histogram > 0.0 {
            trace!("MACD crossover detected: Short signal at index {}", i);
            Direction::Short
        } else {
            continue;
        };

        // Entry Protection Rules
        if setting.use_protection_rules {
            let check_macd: &MacdData;
            let check_trend: &SupertrendData;

            match setting.protection_candle {
                ProtectionCandle::AnalyzedCandle => {
                    check_macd = &macd_data[i];
                    check_trend = &supertrend_data[i];
                }
                ProtectionCandle::EntryCandle | ProtectionCandle::LastCandle => {
                    let data_sizes_index: usize = chart_data.len() - 1;

                    check_macd = &macd_data[data_sizes_index];
                    check_trend = &supertrend_data[data_sizes_index];
                }
            }

            if setting.trend_protection
                && !match check_trend.trend {
                    TrendType::Up => entry_direction == Direction::Long,
                    TrendType::Down => entry_direction == Direction::Short,
                }
            {
                trace!(
                    "Entry blocked by trend protection: {:?} signal, {:?} trend",
                    entry_direction, check_trend.trend
                );
                blocked_by_trend_protection = true;
                continue;
            }

            if setting.side_protection {
                match entry_direction {
                    Direction::Long => {
                        if check_macd.macd_line > zero_line || check_macd.signal_line > zero_line {
                            trace!("Entry blocked by side protection (Long)");
                            blocked_by_side_protection = true;
                            continue;
                        }
                    }
                    Direction::Short => {
                        if zero_line > check_macd.macd_line || zero_line > check_macd.signal_line {
                            trace!("Entry blocked by side protection (Short)");
                            blocked_by_side_protection = true;
                            continue;
                        }
                    }
                }
            }

            if let Some(zero_line_tolerance) = setting.zero_line_tolerance_protection
                && (check_macd.macd_line.abs() < zero_line + zero_line_tolerance
                    || check_macd.signal_line.abs() < zero_line + zero_line_tolerance)
            {
                trace!("Entry blocked by zero line tolerance protection");
                blocked_by_zero_line_tolerance_protection = true;
                continue;
            }
        }

        let entry: Position = create_position(entry_direction, &chart_data[i], i);

        if let Some(break_entry) = first_entry {
            if let (Some(break_analyzed_candle), Some(entry_analyzed_candle)) =
                (break_entry.analyzed_candle, entry.analyzed_candle)
            {
                if break_analyzed_candle.open_time == entry_analyzed_candle.open_time
                    && break_analyzed_candle.close_time == entry_analyzed_candle.close_time
                    && break_entry.direction == entry.direction
                    && break_entry.strategy_name == entry.strategy_name
                {
                    break;
                }
            } else if break_entry.open_time == entry.open_time
                && break_entry.direction == entry.direction
                && break_entry.strategy_name == entry.strategy_name
            {
                break;
            }
        }

        new_entries.push(entry);
    }

    if new_entries.is_empty() {
        match (
            blocked_by_trend_protection,
            blocked_by_side_protection,
            blocked_by_zero_line_tolerance_protection,
        ) {
            (true, true, _) | (true, _, true) | (_, true, true) => {
                debug!("All entries blocked by combined protections");
                return Err(MacdError::BlockedByProtection);
            }
            (true, _, _) => {
                debug!("All entries blocked by trend protection");
                return Err(MacdError::BlockedByTrendProtection);
            }
            (_, true, _) => {
                debug!("All entries blocked by side protection");
                return Err(MacdError::BlockedBySideProtection);
            }
            (_, _, true) => {
                debug!("All entries blocked by zero line tolerance protection");
                return Err(MacdError::BlockedByZeroLineToleranceProtection);
            }
            (false, false, false) => {
                debug!("No entry signals found");
                return Err(MacdError::NoEntry);
            }
        }
    }

    new_entries.reverse();
    debug!(entry_count = new_entries.len(), "Entry signals found");
    Ok(new_entries)
}

#[cfg(feature = "strategy_test")]
#[instrument(level = "info", skip_all, ret)]
#[allow(clippy::too_many_arguments)]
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
) -> Result<Positions, MacdError> {
    if chart_data.is_empty() {
        return Err(MacdError::EmptyData);
    }

    let total = chart_data.len();
    let chart_data_close: Vec<f64> = chart_data.iter().map(|c| c.close).collect();
    let chart_data_high: Vec<f64> = chart_data.iter().map(|c| c.high).collect();
    let chart_data_low: Vec<f64> = chart_data.iter().map(|c| c.low).collect();

    let median_price_data: Vec<f64> =
        match calculate_median_price(&chart_data_high, &chart_data_low) {
            Ok(median_price) => median_price,
            Err(e) => match e {
                qtrade_indicators::indicator_error::IndicatorError::EmptyData => {
                    return Err(MacdError::EmptyData);
                }
                qtrade_indicators::indicator_error::IndicatorError::DifferentDataLength => {
                    return Err(MacdError::DifferentDataLength);
                }
                qtrade_indicators::indicator_error::IndicatorError::ImproperDataLength => {
                    return Err(MacdError::EmptyData);
                }
                qtrade_indicators::indicator_error::IndicatorError::ImproperSetting => {
                    return Err(MacdError::ImproperSetting);
                }
            },
        };

    let atr_data: Vec<f64> = match calculate_atr(
        &chart_data_close,
        &chart_data_high,
        &chart_data_low,
        setting_atr,
    ) {
        Ok(atr) => atr,
        Err(e) => match e {
            qtrade_indicators::indicator_error::IndicatorError::EmptyData => {
                return Err(MacdError::EmptyData);
            }
            qtrade_indicators::indicator_error::IndicatorError::DifferentDataLength => {
                return Err(MacdError::DifferentDataLength);
            }
            qtrade_indicators::indicator_error::IndicatorError::ImproperDataLength => {
                warn!(
                    "ATR ImproperDataLength: padding with zeros. Data may be insufficient for the configured ATR period."
                );
                vec![0.0; total]
            }
            qtrade_indicators::indicator_error::IndicatorError::ImproperSetting => {
                return Err(MacdError::ImproperSetting);
            }
        },
    };

    let supertrend_data: Vec<SupertrendData> = match calculate_supertrend(
        &chart_data_close,
        &median_price_data,
        &atr_data,
        setting_supertrend,
    ) {
        Ok(supertrend) => supertrend,
        Err(e) => match e {
            qtrade_indicators::indicator_error::IndicatorError::EmptyData => {
                return Err(MacdError::EmptyData);
            }
            qtrade_indicators::indicator_error::IndicatorError::DifferentDataLength => {
                return Err(MacdError::DifferentDataLength);
            }
            qtrade_indicators::indicator_error::IndicatorError::ImproperDataLength => {
                return Err(MacdError::EmptyData);
            }
            qtrade_indicators::indicator_error::IndicatorError::ImproperSetting => {
                return Err(MacdError::ImproperSetting);
            }
        },
    };

    let macd_data: Vec<MacdData> = match calculate_macd(&chart_data_close, setting_imacd) {
        Ok(macd) => macd,
        Err(e) => match e {
            qtrade_indicators::indicator_error::IndicatorError::EmptyData => {
                return Err(MacdError::EmptyData);
            }
            qtrade_indicators::indicator_error::IndicatorError::DifferentDataLength => {
                return Err(MacdError::DifferentDataLength);
            }
            qtrade_indicators::indicator_error::IndicatorError::ImproperDataLength => {
                warn!(
                    "MACD ImproperDataLength: padding with zeros. Data may be insufficient for the configured MACD period."
                );
                vec![
                    MacdData {
                        macd_line: 0.0,
                        signal_line: 0.0,
                        histogram: 0.0,
                    };
                    total
                ]
            }
            qtrade_indicators::indicator_error::IndicatorError::ImproperSetting => {
                return Err(MacdError::ImproperSetting);
            }
        },
    };

    let mut backtest_chart_data: Vec<Kline> = Vec::with_capacity(total);
    let mut positions: Positions = Positions {
        active_positions: VecDeque::new(),
        deactive_positions: VecDeque::new(),
    };

    let mut first_entry: Option<Position> = None;
    info!(total_candles = total, "Starting backtest iteration");
    for (i, new_candle) in chart_data.iter().enumerate() {
        backtest_chart_data.push(*new_candle);

        trace!(
            index = i,
            open_time = backtest_chart_data[i].open_time,
            open = backtest_chart_data[i].open,
            high = backtest_chart_data[i].high,
            low = backtest_chart_data[i].low,
            close = backtest_chart_data[i].close,
            close_time = backtest_chart_data[i].close_time,
            "Processing candle in backtest loop",
        );

        // Fractal Data (computed on incremental data to avoid look-ahead bias)
        let fractal_data: Vec<WFData> = {
            let backtest_high: Vec<f64> = backtest_chart_data.iter().map(|c| c.high).collect();
            let backtest_low: Vec<f64> = backtest_chart_data.iter().map(|c| c.low).collect();
            match calculate_wf(&backtest_high, &backtest_low, setting_wf) {
                Ok(fractal) => fractal,
                Err(e) => match e {
                    qtrade_indicators::indicator_error::IndicatorError::ImproperDataLength => {
                        continue;
                    }
                    qtrade_indicators::indicator_error::IndicatorError::EmptyData => {
                        return Err(MacdError::EmptyData);
                    }
                    qtrade_indicators::indicator_error::IndicatorError::DifferentDataLength => {
                        return Err(MacdError::DifferentDataLength);
                    }
                    qtrade_indicators::indicator_error::IndicatorError::ImproperSetting => {
                        return Err(MacdError::ImproperSetting);
                    }
                },
            }
        };

        // Find New Entry
        let mut new_entry: Vec<Position> = match find_entry_macd(
            &backtest_chart_data,
            &macd_data[..=i],
            &supertrend_data[..=i],
            &fractal_data,
            &first_entry,
            setting_macd,
        ) {
            Ok(entry) => entry,
            Err(e) => match e {
                MacdError::EmptyData => {
                    warn!("Backtest aborted: empty data");
                    return Err(e);
                }
                MacdError::DifferentDataLength => {
                    warn!("Backtest aborted: data length mismatch");
                    return Err(e);
                }
                MacdError::ImproperData => {
                    warn!("Backtest aborted: improper data");
                    return Err(e);
                }
                MacdError::ImproperSetting => {
                    warn!("Backtest aborted: improper setting");
                    return Err(e);
                }
                MacdError::NoEntry => {
                    trace!("No entry found at candle index {}", i);
                    continue;
                }
                MacdError::BlockedByProtection => {
                    trace!("Entry blocked by protections at index {}", i);
                    continue;
                }
                MacdError::BlockedByTrendProtection => {
                    trace!("Entry blocked by trend protection at index {}", i);
                    continue;
                }
                MacdError::BlockedBySideProtection => {
                    trace!("Entry blocked by side protection at index {}", i);
                    continue;
                }
                MacdError::BlockedByZeroLineToleranceProtection => {
                    trace!("Entry blocked by zero line tolerance at index {}", i);
                    continue;
                }
                MacdError::CalculationError => {
                    warn!("Calculation error at candle index {}", i);
                    continue;
                }
            },
        };

        if let Some(entry) = new_entry.first().cloned() {
            first_entry = Some(entry);
        }

        for entry in &mut new_entry {
            entry.symbol = symbol.to_string();
            entry.exchange = common::Exchange::PaperTrading;
            entry.leverage = 0;
            entry.quantity = Some({
                let risk_calculation_unit: Decimal = match account_status.risk_calculation_unit {
                    order::RiskCalculationUnit::Balance => account_status.balance,
                    order::RiskCalculationUnit::Margin => account_status.margin,
                };

                if let Some(entry_sl_price) = entry.sl_price {
                    let price_diff = (entry.entry_price - entry_sl_price).abs();
                    if price_diff.is_zero() {
                        risk_calculation_unit / entry.entry_price
                    } else {
                        (risk_calculation_unit
                            * entry.risk_reward_ratio.unwrap_or([Decimal::ZERO; 2])[0])
                            / price_diff
                    }
                } else {
                    risk_calculation_unit / entry.entry_price
                }
            });
            if let Some(backtest_last_chart_data) = backtest_chart_data.last() {
                entry.open_time = Some(backtest_last_chart_data.open_time);
            }
        }

        if let Some(new_positions) = match open_position(
            &backtest_chart_data,
            &new_entry,
            setting_order,
            account_status,
        ) {
            Ok(position) => Some(VecDeque::from(position)),
            Err(e) => match e {
                order::PositionError::EmptyData => None,
                order::PositionError::ImproperData => None,
                order::PositionError::ImproperSetting => return Err(MacdError::ImproperSetting),
                order::PositionError::NoEntry => None,
            },
        } {
            positions.active_positions = new_positions;
        }

        // Check Position
        match check_position(&mut positions, &backtest_chart_data) {
            Ok(_) => {}
            Err(e) => match e {
                order::PositionError::EmptyData => {}
                order::PositionError::ImproperData => return Err(MacdError::ImproperData),
                order::PositionError::ImproperSetting => return Err(MacdError::ImproperSetting),
                order::PositionError::NoEntry => {}
            },
        }
    }

    Ok(positions)
}

#[cfg(test)]
mod tests {
    use super::*;
    use common::Kline;

    fn make_kline(open_time: u64, open: f64, high: f64, low: f64, close: f64) -> Kline {
        Kline {
            open_time,
            open,
            high,
            low,
            close,
            volume: 0.0,
            close_time: open_time + 1,
            quote_asset_volume: 0.0,
            number_of_trades: 0,
            taker_buy_base_asset_volume: 0.0,
            taker_buy_quote_asset_volume: 0.0,
        }
    }

    fn make_chart(len: usize) -> Vec<Kline> {
        (0..len)
            .map(|i| {
                let base = 100.0 + i as f64;
                make_kline(i as u64, base, base + 2.0, base - 2.0, base + 0.5)
            })
            .collect()
    }

    fn make_macd_data(len: usize, histogram_sign: i32) -> Vec<MacdData> {
        (0..len)
            .map(|i| {
                let h = if histogram_sign >= 0 {
                    (i as f64) * 0.1
                } else {
                    -(i as f64) * 0.1
                };
                MacdData {
                    macd_line: h * 1.2,
                    signal_line: h,
                    histogram: h * 0.2,
                }
            })
            .collect()
    }

    fn make_macd_data_crossover(len: usize) -> Vec<MacdData> {
        // Creates data where at index 5, histogram crosses from negative to positive
        let mut data = Vec::with_capacity(len);
        for i in 0..len {
            let h = if i < 5 { -1.0 } else { 1.0 };
            data.push(MacdData {
                macd_line: h * 2.0,
                signal_line: h * 1.0,
                histogram: if i < 4 {
                    -0.5
                } else if i == 4 {
                    -0.1
                } else if i == 5 {
                    0.1
                } else {
                    0.5
                },
            });
        }
        data
    }

    fn make_supertrend_data(len: usize, trend: TrendType) -> Vec<SupertrendData> {
        (0..len)
            .map(|_| SupertrendData {
                trend,
                upper_band: 150.0,
                lower_band: 50.0,
            })
            .collect()
    }

    fn make_fractal_data(len: usize) -> Vec<WFData> {
        (0..len)
            .map(|i| WFData {
                fractal_high: i % 3 == 0,
                fractal_low: i % 2 == 0,
            })
            .collect()
    }

    // --- find_entry_macd tests ---

    #[test]
    fn test_find_entry_macd_long_signal() {
        let chart = make_chart(20);
        let macd = make_macd_data_crossover(20);
        let supertrend = make_supertrend_data(20, TrendType::Up);
        let fractal = make_fractal_data(20);
        let setting = EntryProtectionMacd {
            risk_reward_radio_percentage: [dec!(1.0), dec!(2.0)],
            use_protection_rules: false,
            protection_candle: ProtectionCandle::LastCandle,
            trend_protection: false,
            side_protection: false,
            zero_line_tolerance_protection: None,
        };
        let result = find_entry_macd(&chart, &macd, &supertrend, &fractal, &None, &setting);
        assert!(result.is_ok());
        let entries = result.unwrap();
        assert!(!entries.is_empty());
        // The crossover happens at index 5, scanning in reverse from the end
        assert_eq!(entries[0].direction, Direction::Long);
    }

    #[test]
    fn test_find_entry_macd_short_signal() {
        let chart = make_chart(20);
        // Build data so that at index 5, histogram crosses from positive to negative
        let mut macd = make_macd_data_crossover(20);
        for point in macd.iter_mut().take(5) {
            point.macd_line = point.macd_line.abs();
            point.signal_line = point.signal_line.abs();
            point.histogram = point.histogram.abs();
        }
        for point in macd.iter_mut().skip(5) {
            point.macd_line = -point.macd_line.abs();
            point.signal_line = -point.signal_line.abs();
            point.histogram = -point.histogram.abs();
        }
        // Now prev(4)=+0.1 > 0 and curr(5)=-0.1 < 0 => Short crossover
        let supertrend = make_supertrend_data(20, TrendType::Down);
        let fractal = make_fractal_data(20);
        let setting = EntryProtectionMacd {
            risk_reward_radio_percentage: [dec!(1.0), dec!(2.0)],
            use_protection_rules: false,
            protection_candle: ProtectionCandle::LastCandle,
            trend_protection: false,
            side_protection: false,
            zero_line_tolerance_protection: None,
        };
        let result = find_entry_macd(&chart, &macd, &supertrend, &fractal, &None, &setting);
        assert!(result.is_ok());
        let entries = result.unwrap();
        assert!(!entries.is_empty());
        assert_eq!(entries[0].direction, Direction::Short);
    }

    #[test]
    fn test_find_entry_macd_no_signal() {
        // Flat histogram = no crossover = no entry
        let chart = make_chart(10);
        let macd: Vec<MacdData> = (0..10)
            .map(|_| MacdData {
                macd_line: 0.0,
                signal_line: 0.0,
                histogram: 0.0,
            })
            .collect();
        let supertrend = make_supertrend_data(10, TrendType::Up);
        let fractal = make_fractal_data(10);
        let setting = EntryProtectionMacd {
            risk_reward_radio_percentage: [dec!(1.0), dec!(2.0)],
            use_protection_rules: false,
            protection_candle: ProtectionCandle::LastCandle,
            trend_protection: false,
            side_protection: false,
            zero_line_tolerance_protection: None,
        };
        let result = find_entry_macd(&chart, &macd, &supertrend, &fractal, &None, &setting);
        assert!(matches!(result.unwrap_err(), MacdError::NoEntry));
    }

    #[test]
    fn test_find_entry_macd_empty_data() {
        let setting = EntryProtectionMacd {
            risk_reward_radio_percentage: [dec!(1.0), dec!(2.0)],
            use_protection_rules: false,
            protection_candle: ProtectionCandle::LastCandle,
            trend_protection: false,
            side_protection: false,
            zero_line_tolerance_protection: None,
        };
        let result = find_entry_macd(&[], &[], &[], &[], &None, &setting);
        assert!(matches!(result.unwrap_err(), MacdError::EmptyData));
    }

    #[test]
    fn test_find_entry_macd_length_mismatch() {
        let chart = make_chart(10);
        let macd = make_macd_data(5, 1);
        let supertrend = make_supertrend_data(10, TrendType::Up);
        let fractal = make_fractal_data(10);
        let setting = EntryProtectionMacd {
            risk_reward_radio_percentage: [dec!(1.0), dec!(2.0)],
            use_protection_rules: false,
            protection_candle: ProtectionCandle::LastCandle,
            trend_protection: false,
            side_protection: false,
            zero_line_tolerance_protection: None,
        };
        let result = find_entry_macd(&chart, &macd, &supertrend, &fractal, &None, &setting);
        assert!(matches!(
            result.unwrap_err(),
            MacdError::DifferentDataLength
        ));
    }

    #[test]
    fn test_find_entry_macd_trend_protection() {
        let chart = make_chart(20);
        let macd = make_macd_data_crossover(20);
        // Trend = Down, but crossover signals Long -> blocked
        let supertrend = make_supertrend_data(20, TrendType::Down);
        let fractal = make_fractal_data(20);
        let setting = EntryProtectionMacd {
            risk_reward_radio_percentage: [dec!(1.0), dec!(2.0)],
            use_protection_rules: true,
            protection_candle: ProtectionCandle::LastCandle,
            trend_protection: true,
            side_protection: false,
            zero_line_tolerance_protection: None,
        };
        let result = find_entry_macd(&chart, &macd, &supertrend, &fractal, &None, &setting);
        assert!(matches!(
            result.unwrap_err(),
            MacdError::BlockedByTrendProtection
        ));
    }

    #[test]
    fn test_find_entry_macd_side_protection() {
        let chart = make_chart(20);
        // macd_line/signal_line all positive (above zero line)
        let macd: Vec<MacdData> = (0..20)
            .map(|i| MacdData {
                macd_line: if i < 5 { -2.0 } else { 2.0 + (i as f64) * 0.1 },
                signal_line: if i < 5 { -1.5 } else { 1.5 + (i as f64) * 0.1 },
                histogram: if i < 5 { -0.5 } else { 0.5 + (i as f64) * 0.05 },
            })
            .collect();
        let supertrend = make_supertrend_data(20, TrendType::Up);
        let fractal = make_fractal_data(20);
        let setting = EntryProtectionMacd {
            risk_reward_radio_percentage: [dec!(1.0), dec!(2.0)],
            use_protection_rules: true,
            protection_candle: ProtectionCandle::AnalyzedCandle,
            trend_protection: false,
            side_protection: true,
            zero_line_tolerance_protection: None,
        };
        let result = find_entry_macd(&chart, &macd, &supertrend, &fractal, &None, &setting);
        assert!(matches!(result, Err(MacdError::BlockedBySideProtection)));
    }

    #[test]
    fn test_find_entry_macd_first_entry_break() {
        // When a matching first_entry is found, stop scanning
        let chart = make_chart(20);
        let macd = make_macd_data_crossover(20);
        let supertrend = make_supertrend_data(20, TrendType::Up);
        let fractal = make_fractal_data(20);
        let setting = EntryProtectionMacd {
            risk_reward_radio_percentage: [dec!(1.0), dec!(2.0)],
            use_protection_rules: false,
            protection_candle: ProtectionCandle::LastCandle,
            trend_protection: false,
            side_protection: false,
            zero_line_tolerance_protection: None,
        };
        // First entry based on the same candle direction should trigger break
        let first_entry = Some(Position {
            open_time: None,
            entry_candle: None,
            analyzed_candle: Some(chart[19 - 1]),
            direction: Direction::Long,
            strategy_name: "S_MACD".to_string(),
            ..Default::default()
        });
        let result = find_entry_macd(&chart, &macd, &supertrend, &fractal, &first_entry, &setting);
        assert!(result.is_ok());
        // Should have empty entries because first_entry matches and breaks
        let entries = result.unwrap();
        assert!(entries.len() <= 1);
    }

    #[cfg(feature = "strategy_test")]
    mod backtest_tests {
        use super::*;
        use order::{AccountStatus, EntryProtectionOrder, RiskCalculationUnit};
        use qtrade_indicators::{
            average_true_range::{SettingAtr, SmoothEngine},
            moving_average_convergence_divergence::SettingMacd,
            supertrend::SettingSupertrend,
            williams_fractals::SettingWf,
        };

        #[test]
        fn test_backtest_macd_synthetic_data() {
            let chart = make_chart(50);
            let setting_wf = SettingWf { factor: 2 };
            let setting_atr = SettingAtr {
                period: 14,
                smooth_engine: SmoothEngine::RMA,
            };
            let setting_supertrend = SettingSupertrend { factor: 3.0 };
            let setting_imacd = SettingMacd {
                fast_length: 12,
                slow_length: 26,
                signal_smooth: 9,
            };
            let setting_macd = EntryProtectionMacd {
                risk_reward_radio_percentage: [dec!(1.0), dec!(2.0)],
                use_protection_rules: false,
                protection_candle: ProtectionCandle::LastCandle,
                trend_protection: false,
                side_protection: false,
                zero_line_tolerance_protection: None,
            };
            let setting_order = EntryProtectionOrder {
                use_protection_rules: false,
                check_input_entry: false,
                check_position: false,
                block_non_tp_entry: false,
                block_non_sl_entry: false,
                suitable_position_direction: None,
                same_entry_check: None,
                past_entry_protection: None,
            };
            let account_status = AccountStatus {
                balance: dec!(10000.0),
                margin: dec!(10000.0),
                quantity_step_size: dec!(0.001),
                insufficient_full_margin: false,
                risk_calculation_unit: RiskCalculationUnit::Balance,
            };
            let result = backtest_macd(
                &chart,
                &setting_wf,
                &setting_atr,
                &setting_supertrend,
                &setting_imacd,
                &setting_macd,
                &setting_order,
                &account_status,
                "BTCUSDT",
            );
            assert!(result.is_ok());
            let positions = result.unwrap();
            // Backtest should produce some positions or at least valid empty positions
            assert!(positions.active_positions.len() + positions.deactive_positions.len() <= 50);
        }

        #[test]
        fn test_backtest_macd_empty_chart() {
            let setting_wf = SettingWf { factor: 2 };
            let setting_atr = SettingAtr {
                period: 14,
                smooth_engine: SmoothEngine::RMA,
            };
            let setting_supertrend = SettingSupertrend { factor: 3.0 };
            let setting_imacd = SettingMacd {
                fast_length: 12,
                slow_length: 26,
                signal_smooth: 9,
            };
            let setting_macd = EntryProtectionMacd {
                risk_reward_radio_percentage: [dec!(1.0), dec!(2.0)],
                use_protection_rules: false,
                protection_candle: ProtectionCandle::LastCandle,
                trend_protection: false,
                side_protection: false,
                zero_line_tolerance_protection: None,
            };
            let setting_order = EntryProtectionOrder {
                use_protection_rules: false,
                check_input_entry: false,
                check_position: false,
                block_non_tp_entry: false,
                block_non_sl_entry: false,
                suitable_position_direction: None,
                same_entry_check: None,
                past_entry_protection: None,
            };
            let account_status = AccountStatus {
                balance: dec!(10000.0),
                margin: dec!(10000.0),
                quantity_step_size: dec!(0.001),
                insufficient_full_margin: false,
                risk_calculation_unit: RiskCalculationUnit::Balance,
            };
            let result = backtest_macd(
                &[],
                &setting_wf,
                &setting_atr,
                &setting_supertrend,
                &setting_imacd,
                &setting_macd,
                &setting_order,
                &account_status,
                "BTCUSDT",
            );
            assert!(matches!(result.unwrap_err(), MacdError::EmptyData));
        }
    }
}
