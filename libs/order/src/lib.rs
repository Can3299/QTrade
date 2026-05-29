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
