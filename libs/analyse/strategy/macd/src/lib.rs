#[cfg(feature = "strategy_test")]
use std::collections::VecDeque;
use std::error::Error;
use std::fmt;

use common::{Direction, Kline, OrderType, PositionResult};
#[cfg(feature = "strategy_test")]
use indicator::{
    average_true_range::{SettingAtr, calculate_atr},
    median_price::calculate_median_price,
    moving_average_convergence_divergence::{SettingMacd, calculate_macd},
    supertrend::{SettingSupertrend, calculate_supertrend},
    williams_fractals::{SettingWf, calculate_wf},
};
use indicator::{
    moving_average_convergence_divergence::MacdData,
    supertrend::{SupertrendData, TrendType},
    williams_fractals::WFData,
};
use order::Position;
#[cfg(feature = "strategy_test")]
use order::{AccountStatus, EntryProtectionOrder, Positions, check_position, open_position};
use rust_decimal::prelude::FromPrimitive;
use rust_decimal::{Decimal, dec};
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
        return Err(MacdError::EmptyData);
    }
    if chart_data.len() != macd_data.len()
        || macd_data.len() != supertrend_data.len()
        || supertrend_data.len() != fractal_data.len()
    {
        return Err(MacdError::DifferentDataLength);
    }

    let mut new_entries: Vec<Position> = Vec::new();
    let zero_line: f64 = 0.0;

    let last_candle: &Kline = chart_data.last().ok_or(MacdError::CalculationError)?;
    let last_candle_open: Decimal = rust_decimal::Decimal::from_f64_retain(last_candle.open)
        .ok_or(MacdError::CalculationError)?;
    let create_position =
        |direction: Direction, analyzed_candle: &Kline, current_idx: usize| -> Position {
            let mut entry: Position = Position::default();
            entry.id = Uuid::new_v4().to_string();
            // entry.symbol = String::from("");
            entry.direction = direction;
            entry.order_type = OrderType::Market;
            entry.status = PositionResult::Pending;
            // entry.leverage = 0;
            // entry.quantity = dec!(0.0);
            entry.entry_price = last_candle_open;
            // entry.tp_price = dec!(0.0);
            // entry.sl_price = dec!(0.0);
            entry.exit_price = None;
            // entry.fees = order::TradeFees {
            //     entry_fee: dec!(0.0),
            //     exit_fee: dec!(0.0),
            //     funding_fee: dec!(0.0),
            // };
            entry.risk_reward_ratio = [
                setting.risk_reward_radio_percentage[0] / dec!(100.0),
                setting.risk_reward_radio_percentage[1] / dec!(100.0),
            ];
            // entry.realized_pnl = dec!(0.0);
            // entry.unrealized_pnl = dec!(0.0);
            entry.create_time = last_candle.open_time;
            entry.open_time = None;
            entry.close_time = None;
            entry.entry_candle = Some(*last_candle);
            entry.analyzed_candle = Some(*analyzed_candle);
            entry.exit_candle = None;
            entry.strategy_name = String::from("S_MACD");
            entry.position_note = String::from("");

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
            Direction::Long
        } else if curr.histogram < 0.0 && prev.histogram > 0.0 {
            Direction::Short
        } else {
            continue;
        };

        // Entry Protection Rules
        if setting.use_protection_rules {
            // let check_candle: &Kline;
            let check_macd: &MacdData;
            let check_trend: &SupertrendData;

            match setting.protection_candle {
                ProtectionCandle::AnalyzedCandle => {
                    // check_candle = &chart_data[i];
                    check_macd = &macd_data[i];
                    check_trend = &supertrend_data[i];
                }
                ProtectionCandle::EntryCandle | ProtectionCandle::LastCandle => {
                    let data_sizes_index: usize = chart_data.len() - 1;

                    // check_candle = &chart_data[data_sizes_index];
                    check_macd = &macd_data[data_sizes_index];
                    check_trend = &supertrend_data[data_sizes_index];
                }
            }

            if setting.trend_protection
                && !match check_trend.trend {
                    TrendType::Up => entry_direction == Direction::Long,
                    TrendType::Down => entry_direction == Direction::Short,
                } {
                    blocked_by_trend_protection = true;
                    continue;
                }

            if setting.side_protection {
                match entry_direction {
                    Direction::Long => {
                        if check_macd.macd_line > zero_line || check_macd.signal_line > zero_line {
                            blocked_by_side_protection = true;
                            continue;
                        }
                    }
                    Direction::Short => {
                        if zero_line > check_macd.macd_line || zero_line > check_macd.signal_line {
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
                return Err(MacdError::BlockedByProtection);
            }
            (true, _, _) => return Err(MacdError::BlockedByTrendProtection),
            (_, true, _) => return Err(MacdError::BlockedBySideProtection),
            (_, _, true) => return Err(MacdError::BlockedByZeroLineToleranceProtection),
            (false, false, false) => return Err(MacdError::NoEntry),
        }
    }

    new_entries.reverse();
    Ok(new_entries)
}

#[cfg(feature = "strategy_test")]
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

    let mut backtest_chart_data: Vec<Kline> = Vec::new();
    let mut positions: Positions = Positions {
        active_positions: VecDeque::new(),
        deactive_positions: VecDeque::new(),
    };

    let mut first_entry: Option<Position> = None;
    for (i, new_candle) in chart_data.iter().enumerate() {
        backtest_chart_data.push(*new_candle);

        // Print Status
        println!(
            "{}) Open Time: {}, Open: {}, High: {}, Low: {}, Close: {}, Close Time: {}",
            i,
            backtest_chart_data[i].open_time,
            backtest_chart_data[i].open,
            backtest_chart_data[i].high,
            backtest_chart_data[i].low,
            backtest_chart_data[i].close,
            backtest_chart_data[i].close_time,
        );

        // Custom Chart Data
        let chart_data_close: Vec<f64> = backtest_chart_data.iter().map(|c| c.close).collect();
        let chart_data_high: Vec<f64> = backtest_chart_data.iter().map(|c| c.high).collect();
        let chart_data_low: Vec<f64> = backtest_chart_data.iter().map(|c| c.low).collect();

        // Indicator
        let median_price_data: Vec<f64> =
            match calculate_median_price(&chart_data_high, &chart_data_low) {
                Ok(median_price) => median_price,
                Err(e) => match e {
                    indicator::indicator_error::IndicatorError::EmptyData => {
                        return Err(MacdError::EmptyData);
                    }
                    indicator::indicator_error::IndicatorError::DifferentDataLength => {
                        return Err(MacdError::DifferentDataLength);
                    }
                    indicator::indicator_error::IndicatorError::ImproperDataLength => continue,
                    indicator::indicator_error::IndicatorError::ImproperSetting => {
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
                indicator::indicator_error::IndicatorError::EmptyData => {
                    return Err(MacdError::EmptyData);
                }
                indicator::indicator_error::IndicatorError::DifferentDataLength => {
                    return Err(MacdError::DifferentDataLength);
                }
                indicator::indicator_error::IndicatorError::ImproperDataLength => continue,
                indicator::indicator_error::IndicatorError::ImproperSetting => {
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
                indicator::indicator_error::IndicatorError::EmptyData => {
                    return Err(MacdError::EmptyData);
                }
                indicator::indicator_error::IndicatorError::DifferentDataLength => {
                    return Err(MacdError::DifferentDataLength);
                }
                indicator::indicator_error::IndicatorError::ImproperDataLength => continue,
                indicator::indicator_error::IndicatorError::ImproperSetting => {
                    return Err(MacdError::ImproperSetting);
                }
            },
        };

        let macd_data: Vec<MacdData> = match calculate_macd(&chart_data_close, setting_imacd) {
            Ok(macd) => macd,
            Err(e) => match e {
                indicator::indicator_error::IndicatorError::EmptyData => {
                    return Err(MacdError::EmptyData);
                }
                indicator::indicator_error::IndicatorError::DifferentDataLength => {
                    return Err(MacdError::DifferentDataLength);
                }
                indicator::indicator_error::IndicatorError::ImproperDataLength => continue,
                indicator::indicator_error::IndicatorError::ImproperSetting => {
                    return Err(MacdError::ImproperSetting);
                }
            },
        };

        let fractal_data: Vec<WFData> =
            match calculate_wf(&chart_data_high, &chart_data_low, setting_wf) {
                Ok(fractal) => fractal,
                Err(e) => match e {
                    indicator::indicator_error::IndicatorError::EmptyData => {
                        return Err(MacdError::EmptyData);
                    }
                    indicator::indicator_error::IndicatorError::DifferentDataLength => {
                        return Err(MacdError::DifferentDataLength);
                    }
                    indicator::indicator_error::IndicatorError::ImproperDataLength => continue,
                    indicator::indicator_error::IndicatorError::ImproperSetting => {
                        return Err(MacdError::ImproperSetting);
                    }
                },
            };

        // Find New Entry
        let mut new_entry: Vec<Position> = match find_entry_macd(
            &backtest_chart_data,
            &macd_data,
            &supertrend_data,
            &fractal_data,
            &first_entry,
            setting_macd,
        ) {
            Ok(entry) => entry,
            Err(e) => match e {
                MacdError::EmptyData => return Err(e),
                MacdError::DifferentDataLength => return Err(e),
                MacdError::ImproperData => return Err(e),
                MacdError::ImproperSetting => return Err(e),
                MacdError::NoEntry => continue,
                MacdError::BlockedByProtection => continue,
                MacdError::BlockedByTrendProtection => continue,
                MacdError::BlockedBySideProtection => continue,
                MacdError::BlockedByZeroLineToleranceProtection => continue,
                MacdError::CalculationError => continue,
            },
        };

        if let Some(entry) = new_entry.first().cloned() {
            if first_entry.is_none() {
                first_entry = Some(entry);
                continue;
            }
            first_entry = Some(entry);
        }

        for entry in &mut new_entry {
            entry.symbol = symbol.to_string();
            entry.exchange = common::Exchange::PaperTrading;
            entry.leverage = 0;
            entry.quantity = {
                let risk_calculation_unit: Decimal = match account_status.risk_calculation_unit {
                    order::RiskCalculationUnit::Balance => account_status.balance,
                    order::RiskCalculationUnit::Margin => account_status.margin,
                };

                if let Some(entry_sl_price) = entry.sl_price {
                    let price_diff = (entry.entry_price - entry_sl_price).abs();
                    if price_diff.is_zero() {
                        risk_calculation_unit / entry.entry_price
                    } else {
                        (risk_calculation_unit * entry.risk_reward_ratio[0]) / price_diff
                    }
                } else {
                    risk_calculation_unit / entry.entry_price
                }
            };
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
