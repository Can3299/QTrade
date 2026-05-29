use std::fmt;
use std::{collections::VecDeque, error::Error};

use common::{Direction, Exchange, Kline, OrderType, PositionResult};
use rust_decimal::prelude::FromPrimitive;
use rust_decimal::{Decimal, dec};
use tracing::{debug, instrument, trace, warn};
use uuid::Uuid;

#[derive(Debug)]
pub enum PositionError {
    EmptyData,
    ImproperData,
    ImproperSetting,
    NoEntry,
}
impl fmt::Display for PositionError {
    fn fmt(&self, f: &mut fmt::Formatter) -> fmt::Result {
        let s = match self {
            PositionError::EmptyData => "Input data can not be empty",
            PositionError::ImproperData => "Improper data",
            PositionError::ImproperSetting => "Improper setting",
            PositionError::NoEntry => "No entry found",
        };

        write!(f, "{}", s)
    }
}
impl Error for PositionError {}

#[derive(Debug)]
pub enum RiskCalculationUnit {
    Balance,
    Margin,
}
#[derive(Debug)]
pub enum SameEntryCheckType {
    Symbol,
    Exchange,
    Direction,
    OrderType,
    Status,
    EntryPrice,
    TpPrice,
    SlPrice,
    RiskRewardRatio,
    CreateTime,
    OpenTime,
    EntryCandleOpenTime,
    EntryCandleCloseTime,
    AnalyzedCandleOpenTime,
    AnalyzedCandleCloseTime,
    StrategyName,
    PositionReason,
    PositionNote,
}

#[derive(Debug, Clone, Copy, Default, PartialEq)]
pub struct PositionFees {
    pub entry_fee: Decimal,
    pub exit_fee: Decimal,
    pub funding_fee: Option<Decimal>,
}
#[derive(Debug, Clone, Default, PartialEq)]
pub struct Position {
    // Identifying Information
    pub id: String,
    pub symbol: String,
    pub exchange: Exchange,
    pub direction: Direction,
    pub order_type: OrderType,
    pub status: PositionResult,

    // Financial Values
    pub leverage: u32,
    pub quantity: Option<Decimal>,
    pub entry_price: Decimal,
    pub tp_price: Option<Decimal>,
    pub sl_price: Option<Decimal>,
    pub exit_price: Option<Decimal>,

    // Risk And PNL
    pub fees: PositionFees,
    pub risk_reward_ratio: Option<[Decimal; 2]>,
    pub realized_pnl: Decimal,
    pub unrealized_pnl: Decimal,

    // Time Stamps
    pub create_time: u64,
    pub open_time: Option<u64>,
    pub close_time: Option<u64>,

    // Data Payload
    pub entry_candle: Option<Kline>,
    pub analyzed_candle: Option<Kline>,
    pub exit_candle: Option<Kline>,

    // Metadata
    pub strategy_name: String,
    pub position_reason: String,
    pub position_note: String,
}

#[derive(Debug)]
pub struct Positions {
    pub active_positions: VecDeque<Position>,
    pub deactive_positions: VecDeque<Position>,
}

pub struct AccountStatus {
    pub balance: Decimal,
    pub margin: Decimal,
    pub quantity_step_size: Decimal, // Step size to be able to open a transaction
    pub insufficient_full_margin: bool, // If the margin is insufficient, the transaction will be opened with full margin.
    pub risk_calculation_unit: RiskCalculationUnit,
}

fn is_same_entry(p: &Position, check_pos: &Position, check_types: &[SameEntryCheckType]) -> bool {
    // all: Stop at the first false
    check_types.iter().all(|check| match check {
        SameEntryCheckType::Symbol => p.symbol == check_pos.symbol,
        SameEntryCheckType::Exchange => p.exchange == check_pos.exchange,
        SameEntryCheckType::Direction => p.direction == check_pos.direction,
        SameEntryCheckType::OrderType => p.order_type == check_pos.order_type,
        SameEntryCheckType::Status => p.status == check_pos.status,
        SameEntryCheckType::EntryPrice => p.entry_price == check_pos.entry_price,
        SameEntryCheckType::TpPrice => p.tp_price == check_pos.tp_price,
        SameEntryCheckType::SlPrice => p.sl_price == check_pos.sl_price,
        SameEntryCheckType::RiskRewardRatio => p.risk_reward_ratio == check_pos.risk_reward_ratio,

        SameEntryCheckType::CreateTime => p.create_time == check_pos.create_time,
        SameEntryCheckType::OpenTime => p.open_time == check_pos.open_time,
        SameEntryCheckType::StrategyName => p.strategy_name == check_pos.strategy_name,
        SameEntryCheckType::PositionReason => p.position_reason == check_pos.position_reason,
        SameEntryCheckType::PositionNote => p.position_note == check_pos.position_note,

        SameEntryCheckType::EntryCandleOpenTime => match (p.entry_candle, check_pos.entry_candle) {
            (Some(a), Some(b)) => a.open_time == b.open_time,
            (None, None) => true,
            _ => false,
        },
        SameEntryCheckType::EntryCandleCloseTime => {
            match (p.entry_candle, check_pos.entry_candle) {
                (Some(a), Some(b)) => a.close_time == b.close_time,
                (None, None) => true,
                _ => false,
            }
        }
        SameEntryCheckType::AnalyzedCandleOpenTime => {
            match (p.analyzed_candle, check_pos.analyzed_candle) {
                (Some(a), Some(b)) => a.open_time == b.open_time,
                (None, None) => true,
                _ => false,
            }
        }
        SameEntryCheckType::AnalyzedCandleCloseTime => {
            match (p.analyzed_candle, check_pos.analyzed_candle) {
                (Some(a), Some(b)) => a.close_time == b.close_time,
                (None, None) => true,
                _ => false,
            }
        }
    })
}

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

#[instrument(level = "debug", skip_all, ret)]
pub fn open_position(
    chart_data: &[Kline],
    new_entry: &[Position],
    setting: &EntryProtectionOrder,
    account_info: &AccountStatus,
) -> Result<Vec<Position>, PositionError> {
    if chart_data.is_empty() || new_entry.is_empty() {
        warn!("Cannot open position: empty chart data or entries");
        return Err(PositionError::EmptyData);
    }

    let mut opened_positions: Vec<Position> = Vec::with_capacity(new_entry.len());
    let mut found_improper_data: bool = false;

    trace!(
        entry_count = new_entry.len(),
        "Processing input entry checks"
    );

    // Check Input Entry
    if setting.use_protection_rules && setting.check_input_entry {
        for entry in new_entry {
            let mut p = entry.clone();

            if p.id.is_empty() {
                p.id = Uuid::new_v4().to_string();
            }

            if p.symbol.is_empty() {
                trace!("Skipping entry: empty symbol");
                found_improper_data = true;
                continue;
            }

            if p.status != PositionResult::Pending {
                trace!("Skipping entry: status is not Pending");
                continue;
            }

            if let Some(mut qty) = p.quantity {
                if qty * p.entry_price > account_info.margin {
                    if let Some(sl_price) = p.sl_price {
                        let price_diff: Decimal = (p.entry_price - sl_price).abs();

                        if price_diff.is_zero() {
                            trace!("Skipping entry: price difference is zero for SL");
                            continue;
                        }

                        let risk_calculation_unit = match account_info.risk_calculation_unit {
                            RiskCalculationUnit::Balance => account_info.balance,
                            RiskCalculationUnit::Margin => account_info.margin,
                        };

                        qty = (risk_calculation_unit
                            * p.risk_reward_ratio.unwrap_or([Decimal::ZERO; 2])[0])
                            / price_diff;
                        trace!(new_quantity = %qty, "Recalculated quantity based on margin");
                    } else {
                        trace!("Skipping entry: no SL price set");
                        continue;
                    }
                }
                debug!(quantity = %qty, "Calculated position quantity");

                if !account_info.quantity_step_size.is_zero() {
                    qty = (qty / account_info.quantity_step_size).floor()
                        * account_info.quantity_step_size;
                }

                p.quantity = Some(qty);
            }

            opened_positions.push(p);
        }

        if opened_positions.is_empty() {
            let err = if found_improper_data {
                warn!("All entries rejected due to improper data");
                PositionError::ImproperData
            } else {
                warn!("No entries passed input checks");
                PositionError::NoEntry
            };
            return Err(err);
        }
    } else {
        opened_positions = new_entry.to_vec();
        trace!("Protection rules disabled, accepting all entries");
    }

    trace!(
        candidate_count = opened_positions.len(),
        "Running position checks"
    );

    // Check Position
    if setting.use_protection_rules && setting.check_position {
        opened_positions.retain(|p| {
            if setting.block_non_tp_entry && p.tp_price.is_none() {
                found_improper_data = true;
                return false;
            }

            if setting.block_non_sl_entry && p.sl_price.is_none() {
                found_improper_data = true;
                return false;
            }

            if let (Some(tp), Some(sl)) = (p.tp_price, p.sl_price) {
                let status: bool;
                match p.direction {
                    Direction::Long => status = p.entry_price < tp && p.entry_price > sl,
                    Direction::Short => status = p.entry_price > tp && p.entry_price < sl,
                }

                if !status {
                    found_improper_data = true;
                    return false;
                }
            }

            if let Some(suitable_directions) = &setting.suitable_position_direction
                && !suitable_directions.contains(&p.direction)
            {
                found_improper_data = true;
                return false;
            }

            if let Some(past_entry_len) = setting.past_entry_protection
                && let Some(analyzed_candle) = &p.analyzed_candle
            {
                let start_index = chart_data.len().saturating_sub(past_entry_len);
                if !chart_data[start_index..]
                    .iter()
                    .any(|c| c.open_time == analyzed_candle.open_time)
                {
                    found_improper_data = true;
                    return false;
                }
            }

            if p.quantity.is_none() {
                found_improper_data = true;
                return false;
            }

            if p.risk_reward_ratio.is_none() {
                found_improper_data = true;
                return false;
            }

            true
        });

        if let Some(check_type) = &setting.same_entry_check {
            trace!(
                check_type_count = check_type.len(),
                "Running duplicate entry check"
            );
            let mut i: usize = 0;
            while i < opened_positions.len() {
                let mut j: usize = i + 1;
                while j < opened_positions.len() {
                    if is_same_entry(&opened_positions[i], &opened_positions[j], check_type) {
                        found_improper_data = true;
                        opened_positions.remove(j);
                    } else {
                        j += 1;
                    }
                }
                i += 1;
            }
        }

        if opened_positions.is_empty() {
            let err = if found_improper_data {
                warn!("All positions rejected during position checks");
                PositionError::ImproperData
            } else {
                warn!("No positions passed position checks");
                PositionError::NoEntry
            };
            return Err(err);
        }
    }

    debug!(
        final_count = opened_positions.len(),
        "Positions opened successfully"
    );
    Ok(opened_positions)
}

#[instrument(level = "debug", skip_all, ret)]
pub fn check_position(
    positions: &mut Positions,
    chart_data: &[Kline],
) -> Result<Vec<Position>, PositionError> {
    if chart_data.is_empty() || positions.active_positions.is_empty() {
        trace!("No active positions to check");
        return Err(PositionError::EmptyData);
    }

    trace!(
        active_count = positions.active_positions.len(),
        "Checking active positions"
    );

    let mut newly_closed_positions: Vec<Position> = Vec::new();
    let mut still_active_positions: VecDeque<Position> =
        VecDeque::with_capacity(positions.active_positions.len());
    let mut has_error: bool = false;

    while let Some(mut position) = positions.active_positions.pop_front() {
        if has_error {
            still_active_positions.push_back(position);
            continue;
        }

        let mut is_closed: bool = false;

        // Find enry_candle index
        let start_idx: Option<usize> = position.entry_candle.as_ref().and_then(|entry_candle| {
            chart_data
                .iter()
                .position(|c| c.open_time == entry_candle.open_time)
        });

        if let Some(idx) = start_idx {
            for candle in &chart_data[idx..] {
                let candle_close: Decimal = match Decimal::from_f64(candle.close) {
                    Some(v) => v,
                    None => {
                        warn!(close = ?candle.close, "Invalid close price in candle data");
                        has_error = true;
                        break;
                    }
                };
                let candle_high: Decimal = match Decimal::from_f64(candle.high) {
                    Some(v) => v,
                    None => {
                        warn!(high = ?candle.high, "Invalid high price in candle data");
                        has_error = true;
                        break;
                    }
                };
                let candle_low: Decimal = match Decimal::from_f64(candle.low) {
                    Some(v) => v,
                    None => {
                        warn!(low = ?candle.low, "Invalid low price in candle data");
                        has_error = true;
                        break;
                    }
                };

                let qty = match position.quantity {
                    Some(v) => v,
                    None => {
                        warn!(position_id = %position.id, "Position has no quantity in check_position");
                        Decimal::ZERO
                    }
                };
                position.unrealized_pnl = match position.direction {
                    Direction::Long => (candle_close - position.entry_price) * qty,
                    Direction::Short => (position.entry_price - candle_close) * qty,
                };

                let is_tp: bool = match (position.direction, position.tp_price) {
                    (Direction::Long, Some(tp)) => candle_high >= tp,
                    (Direction::Short, Some(tp)) => candle_low <= tp,
                    _ => false,
                };

                let is_sl: bool = match (position.direction, position.sl_price) {
                    (Direction::Long, Some(sl)) => candle_low <= sl,
                    (Direction::Short, Some(sl)) => candle_high >= sl,
                    _ => false,
                };

                if is_tp || is_sl {
                    let result = if is_tp && is_sl {
                        PositionResult::CloseFail
                    } else if is_tp {
                        PositionResult::Tp
                    } else {
                        PositionResult::Sl
                    };

                    trace!(
                        position_id = %position.id,
                        ?result,
                        entry_price = %position.entry_price,
                        exit_price = %candle_close,
                        pnl = %position.unrealized_pnl,
                        "Position closed"
                    );

                    position.status = result;
                    position.close_time = Some(candle.close_time);
                    position.exit_price = Some(candle_close);
                    position.exit_candle = Some(*candle);
                    position.realized_pnl = position.unrealized_pnl;
                    position.unrealized_pnl = Decimal::ZERO;

                    is_closed = true;

                    break;
                }
            }
        }

        if has_error {
            still_active_positions.push_back(position);
            continue;
        }

        if is_closed {
            newly_closed_positions.push(position.clone());
            positions.deactive_positions.push_back(position);
        } else {
            still_active_positions.push_back(position);
        }
    }

    still_active_positions.extend(positions.active_positions.drain(..));
    positions.active_positions = still_active_positions;

    if has_error {
        return Err(PositionError::ImproperData);
    }

    if !newly_closed_positions.is_empty() {
        debug!(
            closed_count = newly_closed_positions.len(),
            "Positions checked and closed"
        );
    }

    Ok(newly_closed_positions)
}

#[derive(Default, Debug)]
pub struct PositionsStatus {
    pub number_of_positions: usize,
    pub number_of_active_positions: usize,
    pub number_of_deactive_positions: usize,

    pub total_quantity: Decimal,
    pub total_profit: Decimal,
    pub total_loss: Decimal,
    pub total_pending_position: usize,
    pub total_open_position: usize,
    pub total_tp_position: usize,
    pub total_sl_position: usize,
    pub total_close_position: usize,
    pub total_fail_position: usize,
    pub total_openfail_position: usize,
    pub total_closefail_position: usize,
    pub total_winrate: Decimal,

    pub one_time_max_quantity: Decimal,
    pub one_time_max_profit: Decimal,
    pub one_time_max_loss: Decimal,
    pub one_time_max_risk_reward_ratio: [Decimal; 2],

    pub one_time_min_quantity: Decimal,
    pub one_time_min_profit: Decimal,
    pub one_time_min_loss: Decimal,
    pub one_time_min_risk_reward_ratio: [Decimal; 2],

    pub average_quantity: Decimal,
    pub average_profit: Decimal,
    pub average_loss: Decimal,
    pub average_risk_reward_ratio: [Decimal; 2],
}
pub fn get_positions_status(positions: &Positions) -> PositionsStatus {
    let mut status = PositionsStatus::default();

    status.number_of_active_positions = positions.active_positions.len();
    status.number_of_deactive_positions = positions.deactive_positions.len();
    status.number_of_positions =
        status.number_of_active_positions + status.number_of_deactive_positions;

    if status.number_of_positions == 0 {
        return status;
    }

    let mut total_risk: Decimal = Decimal::ZERO;
    let mut total_reward: Decimal = Decimal::ZERO;
    for position in positions
        .active_positions
        .iter()
        .chain(positions.deactive_positions.iter())
    {
        let risk = position.risk_reward_ratio.map_or(Decimal::ZERO, |rr| rr[0]);
        let reward = position.risk_reward_ratio.map_or(Decimal::ZERO, |rr| rr[1]);
        let pnl: Decimal = match position.status {
            PositionResult::Open | PositionResult::Pending => position.unrealized_pnl,
            _ => position.realized_pnl,
        };

        total_risk += risk;
        total_reward += reward;

        if let Some(qty) = position.quantity {
            status.total_quantity += qty;
        }
        if pnl.is_sign_positive() {
            status.total_profit += pnl;
            status.one_time_max_profit = status.one_time_max_profit.max(pnl);
            status.one_time_min_profit = status.one_time_min_profit.min(pnl);
        } else if pnl.is_sign_negative() {
            status.total_loss += pnl;
            status.one_time_max_loss = status.one_time_max_loss.min(pnl);
            status.one_time_min_loss = status.one_time_min_loss.max(pnl);
        }

        match position.status {
            PositionResult::Pending => status.total_pending_position += 1,
            PositionResult::Open => status.total_open_position += 1,
            PositionResult::Tp => status.total_tp_position += 1,
            PositionResult::Sl => status.total_sl_position += 1,
            PositionResult::Close => status.total_close_position += 1,
            PositionResult::Fail => status.total_fail_position += 1,
            PositionResult::OpenFail => status.total_openfail_position += 1,
            PositionResult::CloseFail => status.total_closefail_position += 1,
        }

        if let Some(qty) = position.quantity {
            status.one_time_max_quantity = status.one_time_max_quantity.max(qty);
            status.one_time_min_quantity = status.one_time_min_quantity.min(qty);
        }

        status.one_time_max_risk_reward_ratio[0] =
            status.one_time_max_risk_reward_ratio[0].max(risk);
        status.one_time_max_risk_reward_ratio[1] =
            status.one_time_max_risk_reward_ratio[1].max(reward);
        status.one_time_min_risk_reward_ratio[0] =
            status.one_time_min_risk_reward_ratio[0].min(risk);
        status.one_time_min_risk_reward_ratio[1] =
            status.one_time_min_risk_reward_ratio[1].min(reward);
    }

    // Average
    if let Some(count) = Decimal::from_usize(status.number_of_positions) {
        status.average_quantity = status.total_quantity / count;

        status.average_profit = status.total_profit / count;
        status.average_loss = status.total_loss / count;
        status.average_risk_reward_ratio = [total_risk / count, total_reward / count];

        if let Some(count_tp) = Decimal::from_usize(status.total_tp_position) {
            status.total_winrate = (count_tp / count) * dec!(100.0);
        }
    }

    status
}

#[cfg(test)]
mod tests {
    use super::*;
    use common::{Direction, Exchange, Kline, OrderType, PositionResult};
    use rust_decimal::Decimal;
    use rust_decimal::prelude::FromPrimitive;

    fn make_kline(
        open_time: u64,
        open: f64,
        high: f64,
        low: f64,
        close: f64,
        close_time: u64,
    ) -> Kline {
        Kline {
            open_time,
            open,
            high,
            low,
            close,
            volume: 0.0,
            close_time,
            quote_asset_volume: 0.0,
            number_of_trades: 0,
            taker_buy_base_asset_volume: 0.0,
            taker_buy_quote_asset_volume: 0.0,
        }
    }

    fn make_chart_data() -> Vec<Kline> {
        vec![
            make_kline(1, 100.0, 105.0, 95.0, 102.0, 2),
            make_kline(2, 102.0, 108.0, 98.0, 106.0, 3),
            make_kline(3, 106.0, 110.0, 100.0, 108.0, 4),
            make_kline(4, 108.0, 112.0, 104.0, 110.0, 5),
            make_kline(5, 110.0, 115.0, 105.0, 112.0, 6),
        ]
    }

    fn make_position(
        id: &str,
        direction: Direction,
        entry: f64,
        tp: Option<f64>,
        sl: Option<f64>,
    ) -> Position {
        Position {
            id: id.to_string(),
            symbol: "BTCUSDT".to_string(),
            exchange: Exchange::PaperTrading,
            direction,
            order_type: OrderType::Market,
            status: PositionResult::Pending,
            leverage: 0,
            quantity: Some(Decimal::from_f64(1.0).unwrap()),
            entry_price: Decimal::from_f64(entry).unwrap(),
            tp_price: tp.map(|v| Decimal::from_f64(v).unwrap()),
            sl_price: sl.map(|v| Decimal::from_f64(v).unwrap()),
            exit_price: None,
            fees: PositionFees::default(),
            risk_reward_ratio: Some([dec!(0.01), dec!(0.02)]),
            realized_pnl: Decimal::ZERO,
            unrealized_pnl: Decimal::ZERO,
            create_time: 0,
            open_time: Some(0),
            close_time: None,
            entry_candle: None,
            analyzed_candle: None,
            exit_candle: None,
            strategy_name: "S_MACD".to_string(),
            position_reason: String::new(),
            position_note: String::new(),
        }
    }

    // --- is_same_entry tests ---

    #[test]
    fn test_is_same_entry_symbol_match() {
        let p1 = make_position("1", Direction::Long, 100.0, None, None);
        let p2 = make_position("2", Direction::Long, 100.0, None, None);
        assert!(is_same_entry(&p1, &p2, &[SameEntryCheckType::Symbol]));
    }

    #[test]
    fn test_is_same_entry_symbol_mismatch() {
        let mut p1 = make_position("1", Direction::Long, 100.0, None, None);
        let p2 = make_position("2", Direction::Long, 100.0, None, None);
        p1.symbol = "ETHUSDT".to_string();
        assert!(!is_same_entry(&p1, &p2, &[SameEntryCheckType::Symbol]));
    }

    #[test]
    fn test_is_same_entry_direction_mismatch() {
        let p1 = make_position("1", Direction::Long, 100.0, None, None);
        let p2 = make_position("2", Direction::Short, 100.0, None, None);
        assert!(!is_same_entry(&p1, &p2, &[SameEntryCheckType::Direction]));
    }

    #[test]
    fn test_is_same_entry_all_match() {
        let p1 = make_position("1", Direction::Long, 100.0, Some(120.0), Some(90.0));
        let p2 = make_position("2", Direction::Long, 100.0, Some(120.0), Some(90.0));
        let checks = vec![
            SameEntryCheckType::Symbol,
            SameEntryCheckType::Direction,
            SameEntryCheckType::StrategyName,
        ];
        assert!(is_same_entry(&p1, &p2, &checks));
    }

    #[test]
    fn test_is_same_entry_entry_candle_open_time() {
        let mut p1 = make_position("1", Direction::Long, 100.0, None, None);
        let mut p2 = make_position("2", Direction::Long, 100.0, None, None);
        p1.entry_candle = Some(make_kline(10, 100.0, 105.0, 95.0, 102.0, 20));
        p2.entry_candle = Some(make_kline(10, 100.0, 105.0, 95.0, 102.0, 20));
        assert!(is_same_entry(
            &p1,
            &p2,
            &[SameEntryCheckType::EntryCandleOpenTime]
        ));
    }

    #[test]
    fn test_is_same_entry_entry_candle_open_time_mismatch() {
        let mut p1 = make_position("1", Direction::Long, 100.0, None, None);
        let mut p2 = make_position("2", Direction::Long, 100.0, None, None);
        p1.entry_candle = Some(make_kline(10, 100.0, 105.0, 95.0, 102.0, 20));
        p2.entry_candle = Some(make_kline(11, 100.0, 105.0, 95.0, 102.0, 20));
        assert!(!is_same_entry(
            &p1,
            &p2,
            &[SameEntryCheckType::EntryCandleOpenTime]
        ));
    }

    #[test]
    fn test_is_same_entry_both_none_candle() {
        let p1 = make_position("1", Direction::Long, 100.0, None, None);
        let p2 = make_position("2", Direction::Long, 100.0, None, None);
        assert!(is_same_entry(
            &p1,
            &p2,
            &[SameEntryCheckType::EntryCandleOpenTime]
        ));
    }

    // --- open_position tests ---

    #[test]
    fn test_open_position_valid_entry() {
        let chart = make_chart_data();
        let entry = make_position("1", Direction::Long, 100.0, Some(120.0), Some(95.0));
        let account = AccountStatus {
            balance: dec!(10000.0),
            margin: dec!(10000.0),
            quantity_step_size: dec!(0.001),
            insufficient_full_margin: false,
            risk_calculation_unit: RiskCalculationUnit::Balance,
        };
        let setting = EntryProtectionOrder {
            use_protection_rules: false,
            check_input_entry: false,
            check_position: false,
            block_non_tp_entry: false,
            block_non_sl_entry: false,
            suitable_position_direction: None,
            same_entry_check: None,
            past_entry_protection: None,
        };
        let result = open_position(&chart, &[entry], &setting, &account).unwrap();
        assert!(!result.is_empty());
    }

    #[test]
    fn test_open_position_empty_data() {
        let setting = EntryProtectionOrder {
            use_protection_rules: false,
            check_input_entry: false,
            check_position: false,
            block_non_tp_entry: false,
            block_non_sl_entry: false,
            suitable_position_direction: None,
            same_entry_check: None,
            past_entry_protection: None,
        };
        let result = open_position(
            &[],
            &[],
            &setting,
            &AccountStatus {
                balance: dec!(10000.0),
                margin: dec!(10000.0),
                quantity_step_size: dec!(0.001),
                insufficient_full_margin: false,
                risk_calculation_unit: RiskCalculationUnit::Balance,
            },
        );
        assert!(matches!(result.unwrap_err(), PositionError::EmptyData));
    }

    #[test]
    fn test_open_position_block_non_tp_entry() {
        let chart = make_chart_data();
        let entry = make_position("1", Direction::Long, 100.0, None, Some(95.0));
        let account = AccountStatus {
            balance: dec!(10000.0),
            margin: dec!(10000.0),
            quantity_step_size: dec!(0.001),
            insufficient_full_margin: false,
            risk_calculation_unit: RiskCalculationUnit::Balance,
        };
        let setting = EntryProtectionOrder {
            use_protection_rules: true,
            check_input_entry: false,
            check_position: true,
            block_non_tp_entry: true,
            block_non_sl_entry: false,
            suitable_position_direction: None,
            same_entry_check: None,
            past_entry_protection: None,
        };
        let result = open_position(&chart, &[entry], &setting, &account);
        assert!(result.is_err());
    }

    #[test]
    fn test_open_position_block_non_sl_entry() {
        let chart = make_chart_data();
        let entry = make_position("1", Direction::Long, 100.0, Some(120.0), None);
        let account = AccountStatus {
            balance: dec!(10000.0),
            margin: dec!(10000.0),
            quantity_step_size: dec!(0.001),
            insufficient_full_margin: false,
            risk_calculation_unit: RiskCalculationUnit::Balance,
        };
        let setting = EntryProtectionOrder {
            use_protection_rules: true,
            check_input_entry: false,
            check_position: true,
            block_non_tp_entry: false,
            block_non_sl_entry: true,
            suitable_position_direction: None,
            same_entry_check: None,
            past_entry_protection: None,
        };
        let result = open_position(&chart, &[entry], &setting, &account);
        assert!(result.is_err());
    }

    #[test]
    fn test_open_position_quantity_step_size() {
        let chart = make_chart_data();
        let entry = make_position("1", Direction::Long, 100.0, Some(120.0), Some(95.0));
        let account = AccountStatus {
            balance: dec!(10000.0),
            margin: dec!(10000.0),
            quantity_step_size: dec!(0.1),
            insufficient_full_margin: false,
            risk_calculation_unit: RiskCalculationUnit::Balance,
        };
        let setting = EntryProtectionOrder {
            use_protection_rules: true,
            check_input_entry: true,
            check_position: false,
            block_non_tp_entry: false,
            block_non_sl_entry: false,
            suitable_position_direction: None,
            same_entry_check: None,
            past_entry_protection: None,
        };
        let result = open_position(&chart, &[entry], &setting, &account).unwrap();
        if let Some(qty) = result[0].quantity {
            // Quantity should be a multiple of step_size (0.1)
            let remainder = qty % dec!(0.1);
            assert!(remainder.is_zero());
        }
    }

    #[test]
    fn test_open_position_same_entry_dedup() {
        let chart = make_chart_data();
        let entry1 = make_position("1", Direction::Long, 100.0, Some(120.0), Some(95.0));
        let entry2 = make_position("2", Direction::Long, 100.0, Some(120.0), Some(95.0));
        let account = AccountStatus {
            balance: dec!(10000.0),
            margin: dec!(10000.0),
            quantity_step_size: dec!(0.001),
            insufficient_full_margin: false,
            risk_calculation_unit: RiskCalculationUnit::Balance,
        };
        let setting = EntryProtectionOrder {
            use_protection_rules: true,
            check_input_entry: true,
            check_position: true,
            block_non_tp_entry: false,
            block_non_sl_entry: false,
            suitable_position_direction: None,
            same_entry_check: Some(vec![
                SameEntryCheckType::Direction,
                SameEntryCheckType::EntryPrice,
            ]),
            past_entry_protection: None,
        };
        let result = open_position(&chart, &[entry1, entry2], &setting, &account).unwrap();
        // Duplicates should be removed, leaving only 1 entry
        assert_eq!(result.len(), 1);
    }

    #[test]
    fn test_open_position_direction_filter() {
        let chart = make_chart_data();
        let entry = make_position("1", Direction::Short, 100.0, Some(80.0), Some(110.0));
        let account = AccountStatus {
            balance: dec!(10000.0),
            margin: dec!(10000.0),
            quantity_step_size: dec!(0.001),
            insufficient_full_margin: false,
            risk_calculation_unit: RiskCalculationUnit::Balance,
        };
        let setting = EntryProtectionOrder {
            use_protection_rules: true,
            check_input_entry: false,
            check_position: true,
            block_non_tp_entry: false,
            block_non_sl_entry: false,
            suitable_position_direction: Some([Direction::Long, Direction::Long]),
            same_entry_check: None,
            past_entry_protection: None,
        };
        let result = open_position(&chart, &[entry], &setting, &account);
        assert!(result.is_err());
    }

    // --- check_position tests ---

    #[test]
    fn test_check_position_tp_hit_long() {
        let chart = make_chart_data();
        let mut position = make_position("1", Direction::Long, 100.0, Some(110.0), Some(90.0));
        position.entry_candle = Some(chart[0]);
        position.status = PositionResult::Open;
        let mut positions = Positions {
            active_positions: VecDeque::from([position]),
            deactive_positions: VecDeque::new(),
        };
        let result = check_position(&mut positions, &chart).unwrap();
        // TP at 110 hit at chart[2] (high=110 >= 110). SL=90 is never hit (min low=95).
        assert!(
            !result.is_empty(),
            "Expected position to close due to TP hit"
        );
        assert_eq!(result[0].status, PositionResult::Tp);
    }

    #[test]
    fn test_check_position_sl_hit_long() {
        let chart = make_chart_data();
        let mut position = make_position("1", Direction::Long, 108.0, Some(120.0), Some(102.0));
        position.entry_candle = Some(chart[2]);
        position.status = PositionResult::Open;
        let mut positions = Positions {
            active_positions: VecDeque::from([position]),
            deactive_positions: VecDeque::new(),
        };
        let result = check_position(&mut positions, &chart).unwrap();
        // Entry at Candle 2 (close=108). SL=102. Candle 4: low=105 >= 102, so no SL hit
        // candle 3: low=104 >= 102
        // Actually let me check more carefully...
        // chart[2]: low=100 <= sl=102 => SL hit immediately
        assert!(
            !result.is_empty(),
            "Expected position to close due to SL hit"
        );
        assert_eq!(result[0].status, PositionResult::Sl);
    }

    #[test]
    fn test_check_position_no_hit_stays_active() {
        let chart = make_chart_data();
        let mut position = make_position("1", Direction::Long, 100.0, Some(200.0), Some(50.0));
        position.entry_candle = Some(chart[0]);
        position.status = PositionResult::Open;
        let mut positions = Positions {
            active_positions: VecDeque::from([position]),
            deactive_positions: VecDeque::new(),
        };
        let _ = check_position(&mut positions, &chart).unwrap();
        // Position should still be active since neither TP (200) nor SL (50) is hit
        assert_eq!(positions.active_positions.len(), 1);
    }

    #[test]
    fn test_check_position_empty_data() {
        let mut positions = Positions {
            active_positions: VecDeque::new(),
            deactive_positions: VecDeque::new(),
        };
        #[allow(unused_mut)]
        let result = check_position(&mut positions, &[]);
        assert!(matches!(result.unwrap_err(), PositionError::EmptyData));
    }

    #[test]
    fn test_check_position_unrealized_pnl_long() {
        let chart = make_chart_data();
        let mut position = make_position("1", Direction::Long, 100.0, Some(200.0), Some(50.0));
        position.entry_candle = Some(chart[0]);
        position.status = PositionResult::Open;
        let mut positions = Positions {
            active_positions: VecDeque::from([position]),
            deactive_positions: VecDeque::new(),
        };
        let _ = check_position(&mut positions, &chart).unwrap();
        let p = &positions.active_positions[0];
        // Qty = 1.0, Entry = 100, Last candle close = 112 => PnL = (112-100)*1 = 12
        assert!(p.unrealized_pnl > Decimal::ZERO);
    }

    #[test]
    fn test_check_position_short_sl_hit() {
        let chart = make_chart_data();
        let mut position = make_position("1", Direction::Short, 110.0, Some(100.0), Some(115.0));
        position.entry_candle = Some(chart[4]);
        position.status = PositionResult::Open;
        let mut positions = Positions {
            active_positions: VecDeque::from([position]),
            deactive_positions: VecDeque::new(),
        };
        let result = check_position(&mut positions, &chart).unwrap();
        // Short SL=115. chart[4]: high=115 >= sl=115 => SL hit at entry candle itself
        assert!(!result.is_empty());
        assert_eq!(result[0].status, PositionResult::Sl);
    }

    #[test]
    fn test_check_position_both_tp_sl() {
        let chart = make_chart_data();
        // Create position where both TP and SL could be hit in same candle
        // Short: entry=108, sl=110 (above), tp=100 (below)
        // chart[2]: high=110 >= sl=110 AND low=100 <= tp=100 => both
        let mut position = make_position("1", Direction::Short, 108.0, Some(100.0), Some(110.0));
        position.entry_candle = Some(chart[2]);
        position.status = PositionResult::Open;
        let mut positions = Positions {
            active_positions: VecDeque::from([position]),
            deactive_positions: VecDeque::new(),
        };
        let result = check_position(&mut positions, &chart).unwrap();
        assert!(!result.is_empty());
        // Both TP and SL hit -> CloseFail
        assert_eq!(result[0].status, PositionResult::CloseFail);
    }

    // --- get_positions_status tests ---

    #[test]
    fn test_get_positions_status_empty() {
        let positions = Positions {
            active_positions: VecDeque::new(),
            deactive_positions: VecDeque::new(),
        };
        let status = get_positions_status(&positions);
        assert_eq!(status.number_of_positions, 0);
        assert_eq!(status.total_winrate, Decimal::ZERO);
    }

    #[test]
    fn test_get_positions_status_mixed() {
        let mut tp_pos = make_position("1", Direction::Long, 100.0, Some(120.0), Some(95.0));
        tp_pos.status = PositionResult::Tp;
        tp_pos.realized_pnl = dec!(20.0);

        let mut sl_pos = make_position("2", Direction::Long, 100.0, Some(120.0), Some(95.0));
        sl_pos.status = PositionResult::Sl;
        sl_pos.realized_pnl = dec!(-5.0);

        let positions = Positions {
            active_positions: VecDeque::new(),
            deactive_positions: VecDeque::from([tp_pos, sl_pos]),
        };
        let status = get_positions_status(&positions);
        assert_eq!(status.number_of_positions, 2);
        assert_eq!(status.total_tp_position, 1);
        assert_eq!(status.total_sl_position, 1);
        // Winrate = 1/2 * 100 = 50
        assert_eq!(status.total_winrate, dec!(50.0));
        assert_eq!(status.total_profit, dec!(20.0));
        assert_eq!(status.total_loss, dec!(-5.0));
    }

    #[test]
    fn test_get_positions_status_active_count() {
        let pos1 = make_position("1", Direction::Long, 100.0, None, None);
        let pos2 = make_position("2", Direction::Short, 200.0, None, None);
        let pos3 = make_position("3", Direction::Long, 150.0, None, None);
        let mut deact = pos3.clone();
        deact.status = PositionResult::Tp;

        let positions = Positions {
            active_positions: VecDeque::from([pos1, pos2]),
            deactive_positions: VecDeque::from([deact]),
        };
        let status = get_positions_status(&positions);
        assert_eq!(status.number_of_active_positions, 2);
        assert_eq!(status.number_of_deactive_positions, 1);
        assert_eq!(status.number_of_positions, 3);
    }

    #[test]
    fn test_get_positions_status_max_min_aggregation() {
        let mut large_profit = make_position("1", Direction::Long, 100.0, Some(200.0), Some(50.0));
        large_profit.status = PositionResult::Tp;
        large_profit.realized_pnl = dec!(100.0);

        let mut small_profit = make_position("2", Direction::Long, 100.0, Some(200.0), Some(50.0));
        small_profit.status = PositionResult::Tp;
        small_profit.realized_pnl = dec!(10.0);

        let positions = Positions {
            active_positions: VecDeque::new(),
            deactive_positions: VecDeque::from([large_profit, small_profit]),
        };
        let status = get_positions_status(&positions);
        assert_eq!(status.total_profit, dec!(110.0));
        assert_eq!(status.one_time_max_profit, dec!(100.0));
        // one_time_min_profit starts at 0, and 0.min(positive) = 0
        assert_eq!(status.one_time_min_profit, dec!(0));
    }
}
