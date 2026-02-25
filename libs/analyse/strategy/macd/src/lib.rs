use std::error::Error;
use std::fmt;

use common::{Direction, Kline, OrderType, PositionResult};
use indicator::{
    moving_average_convergence_divergence::MacdData,
    supertrend::{SupertrendData, TrendType},
    williams_fractals::WFData,
};
use order::Position;
use rust_decimal::Decimal;
use rust_decimal::prelude::FromPrimitive;
use uuid::Uuid;

#[derive(Debug)]
pub enum MacdError {
    EmptyData,
    DifferentDataLength,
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

        return write!(f, "{}", s);
    }
}
impl Error for MacdError {}

pub enum ProtectionCandle {
    AnalyzedCandle,
    EntryCandle,
    LastCandle,
}
pub struct EntryProtectionMacd {
    pub risk_reward_radio: [f64; 2],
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
    latest_entry: &Option<Position>,
    setting: EntryProtectionMacd,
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
    let last_candle_open = match rust_decimal::Decimal::from_f64_retain(last_candle.open) {
        Some(price) => price,
        None => return Err(MacdError::CalculationError),
    };
    let create_position = |direction: Direction, analyzed_candle: &Kline| -> Position {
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
        entry.risk_reward_ratio = match (
            Decimal::from_f64(setting.risk_reward_radio[0]),
            Decimal::from_f64(setting.risk_reward_radio[1]),
        ) {
            (Some(risk), Some(reward)) => [risk, reward],
            _ => [Decimal::new(10, 1), Decimal::new(10, 1)],
        };
        // entry.realized_pnl = dec!(0.0);
        // entry.unrealized_pnl = dec!(0.0);
        entry.create_time = last_candle.open_time;
        entry.open_time = None;
        entry.close_time = None;
        entry.entry_candle = Some(last_candle.clone());
        entry.analyzed_candle = Some(analyzed_candle.clone());
        entry.exit_candle = None;
        entry.strategy_name = String::from("S_MACD");
        entry.position_note = String::from("");

        // SL Price
        for (sl_index, sl_point) in fractal_data.iter().enumerate().rev() {
            match entry.direction {
                Direction::Long => {
                    if sl_point.fractal_low {
                        entry.sl_price = Decimal::from_f64(chart_data[sl_index].low);
                        break;
                    }
                }
                Direction::Short => {
                    if sl_point.fractal_low {
                        entry.sl_price = Decimal::from_f64(chart_data[sl_index].low);
                        break;
                    }
                }
            }
        }

        // TP Price
        entry.tp_price = if let Some(sl_price) = entry.sl_price {
            match entry.direction {
                Direction::Long => Some(
                    entry.entry_price
                        + ((entry.entry_price - sl_price) * entry.risk_reward_ratio[1]),
                ),
                Direction::Short => {
                    Some(sl_price - ((sl_price - entry.entry_price) * entry.risk_reward_ratio[1]))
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
    for i in 1..chart_data.len() {
        let prev = &macd_data[i - 1];
        let curr = &macd_data[i];

        let entry_direction = if curr.histogram > 0.0 && prev.histogram < 0.0 {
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

            if setting.trend_protection {
                if !match check_trend.trend {
                    TrendType::Up => entry_direction == Direction::Long,
                    TrendType::Down => entry_direction == Direction::Short,
                } {
                    blocked_by_trend_protection = true;
                    continue;
                }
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

            if let Some(zero_line_tolerance) = setting.zero_line_tolerance_protection {
                if check_macd.macd_line.abs() < zero_line + zero_line_tolerance
                    || check_macd.signal_line.abs() < zero_line + zero_line_tolerance
                {
                    blocked_by_zero_line_tolerance_protection = true;
                    continue;
                }
            }
        }

        let entry: Position = create_position(entry_direction, &chart_data[i]);

        if let Some(break_entry) = latest_entry {
            if break_entry.analyzed_candle == entry.analyzed_candle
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

    return Ok(new_entries);
}
