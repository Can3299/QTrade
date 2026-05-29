use binance::get_binance_klines_spot;
use common::Direction;
use config::Settings;
use indicator::{
    average_true_range::{SettingAtr, SmoothEngine},
    moving_average_convergence_divergence::SettingMacd,
    supertrend::SettingSupertrend,
    williams_fractals::SettingWf,
};
use macd::{EntryProtectionMacd, ProtectionCandle};
use order::{
    AccountStatus, EntryProtectionOrder, Positions, RiskCalculationUnit, SameEntryCheckType,
};
use reqwest::Client;
use rust_decimal::Decimal;
use rust_decimal::prelude::FromPrimitive;
use std::error::Error;
use std::fmt;
use tracing::{debug, error, info, trace};

#[derive(Debug)]
struct ConfigError(String);

impl fmt::Display for ConfigError {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        write!(f, "{}", self.0)
    }
}

impl Error for ConfigError {}

#[tracing::instrument(ret, level = "trace")]
fn parse_timeframe(s: &str) -> Result<binance::KlinesInterval, ConfigError> {
    match s {
        "Sec1" => Ok(binance::KlinesInterval::Sec1),
        "Min1" => Ok(binance::KlinesInterval::Min1),
        "Min3" => Ok(binance::KlinesInterval::Min3),
        "Min5" => Ok(binance::KlinesInterval::Min5),
        "Min15" => Ok(binance::KlinesInterval::Min15),
        "Min30" => Ok(binance::KlinesInterval::Min30),
        "Hour1" => Ok(binance::KlinesInterval::Hour1),
        "Hour2" => Ok(binance::KlinesInterval::Hour2),
        "Hour4" => Ok(binance::KlinesInterval::Hour4),
        "Hour6" => Ok(binance::KlinesInterval::Hour6),
        "Hour8" => Ok(binance::KlinesInterval::Hour8),
        "Hour12" => Ok(binance::KlinesInterval::Hour12),
        "Day1" => Ok(binance::KlinesInterval::Day1),
        "Day3" => Ok(binance::KlinesInterval::Day3),
        "Week1" => Ok(binance::KlinesInterval::Week1),
        "Month1" => Ok(binance::KlinesInterval::Month1),
        _ => Err(ConfigError(format!(
            "Invalid timeframe value '{s}'. Valid: Sec1, Min1, Min3, Min5, \
             Min15, Min30, Hour1, Hour2, Hour4, Hour6, Hour8, Hour12, Day1, Day3, Week1, Month1"
        ))),
    }
}

#[tracing::instrument(ret, level = "trace")]
fn parse_direction(s: &str) -> Result<Direction, ConfigError> {
    match s {
        "Long" => Ok(Direction::Long),
        "Short" => Ok(Direction::Short),
        _ => Err(ConfigError(format!(
            "Invalid direction value '{s}'. Valid: Long, Short"
        ))),
    }
}

#[tracing::instrument(ret, level = "trace")]
fn parse_risk_calculation_unit(s: &str) -> Result<RiskCalculationUnit, ConfigError> {
    match s {
        "Balance" => Ok(RiskCalculationUnit::Balance),
        "Margin" => Ok(RiskCalculationUnit::Margin),
        _ => Err(ConfigError(format!(
            "Invalid risk_calculation_unit value '{s}'. Valid: Balance, Margin"
        ))),
    }
}

#[tracing::instrument(ret, level = "trace")]
fn parse_smooth_engine(s: &str) -> Result<SmoothEngine, ConfigError> {
    match s {
        "SMA" => Ok(SmoothEngine::SMA),
        "SMMA" => Ok(SmoothEngine::SMMA),
        "EMA" => Ok(SmoothEngine::EMA),
        "RMA" => Ok(SmoothEngine::RMA),
        "WMA" => Ok(SmoothEngine::WMA),
        _ => Err(ConfigError(format!(
            "Invalid smooth_engine value '{s}'. Valid: SMA, SMMA, EMA, RMA, WMA"
        ))),
    }
}

#[tracing::instrument(ret, level = "trace")]
fn parse_protection_candle(s: &str) -> Result<ProtectionCandle, ConfigError> {
    match s {
        "AnalyzedCandle" => Ok(ProtectionCandle::AnalyzedCandle),
        "EntryCandle" => Ok(ProtectionCandle::EntryCandle),
        "LastCandle" => Ok(ProtectionCandle::LastCandle),
        _ => Err(ConfigError(format!(
            "Invalid protection_candle value '{s}'. Valid: AnalyzedCandle, EntryCandle, LastCandle"
        ))),
    }
}

#[tracing::instrument(ret, level = "trace")]
fn parse_same_entry_check_type(s: &str) -> Result<SameEntryCheckType, ConfigError> {
    match s {
        "Symbol" => Ok(SameEntryCheckType::Symbol),
        "Exchange" => Ok(SameEntryCheckType::Exchange),
        "Direction" => Ok(SameEntryCheckType::Direction),
        "OrderType" => Ok(SameEntryCheckType::OrderType),
        "Status" => Ok(SameEntryCheckType::Status),
        "EntryPrice" => Ok(SameEntryCheckType::EntryPrice),
        "TpPrice" => Ok(SameEntryCheckType::TpPrice),
        "SlPrice" => Ok(SameEntryCheckType::SlPrice),
        "RiskRerwardRatio" => Ok(SameEntryCheckType::RiskRerwardRatio),
        "CreateTime" => Ok(SameEntryCheckType::CreateTime),
        "OpenTime" => Ok(SameEntryCheckType::OpenTime),
        "EnteryCandleOpenTime" => Ok(SameEntryCheckType::EnteryCandleOpenTime),
        "EnteryCandleCloseTime" => Ok(SameEntryCheckType::EnteryCandleCloseTime),
        "AnalizedCandleOpenTime" => Ok(SameEntryCheckType::AnalizedCandleOpenTime),
        "AnalizedCandleCloseTime" => Ok(SameEntryCheckType::AnalizedCandleCloseTime),
        "StrategyName" => Ok(SameEntryCheckType::StrategyName),
        "PositionReason" => Ok(SameEntryCheckType::PositionReason),
        "PositionNote" => Ok(SameEntryCheckType::PositionNote),
        _ => Err(ConfigError(format!("Invalid same_entry_check value '{s}'"))),
    }
}

#[tokio::main]
async fn main() -> Result<(), Box<dyn Error>> {
    // -------- Initialize Logging --------
    config::init_tracing();

    // -------- Load Configuration --------
    info!("Loading configuration from config/setting.toml and environment variables");

    let settings: Settings = Settings::load().map_err(|e| {
        error!(?e, "Failed to load configuration");
        e
    })?;

    // -------- Parse Configuration Into Typed Structs --------
    let symbol: &str = &settings.backtest.symbol;
    let timeframe: binance::KlinesInterval = parse_timeframe(&settings.backtest.timeframe)?;
    let chart_data_limit: Option<u16> = Some(settings.backtest.kline_limit);
    let base_url: &str = &settings.binance.base_url;

    info!(
        %symbol,
        timeframe = %settings.backtest.timeframe,
        kline_limit = settings.backtest.kline_limit,
        %base_url,
        "Backtest configuration loaded"
    );

    let balance: Decimal = Decimal::from_f64(settings.account.balance)
        .ok_or("Invalid account.balance value in config")?;
    let margin: Decimal = Decimal::from_f64(settings.account.margin)
        .ok_or("Invalid account.margin value in config")?;
    let quantity_step_size: Decimal = Decimal::from_f64(settings.account.quantity_step_size)
        .ok_or("Invalid account.quantity_step_size value in config")?;
    let risk_calculation_unit: RiskCalculationUnit =
        parse_risk_calculation_unit(&settings.account.risk_calculation_unit)?;

    let account_status: AccountStatus = AccountStatus {
        balance,
        margin,
        quantity_step_size,
        insufficient_full_margin: settings.account.insufficient_full_margin,
        risk_calculation_unit,
    };

    let setting_wf: SettingWf = SettingWf {
        factor: settings.indicator.wf.factor,
    };

    let setting_atr: SettingAtr = SettingAtr {
        period: settings.indicator.atr.period,
        smooth_engine: parse_smooth_engine(&settings.indicator.atr.smooth_engine)?,
    };

    let setting_supertrend: SettingSupertrend = SettingSupertrend {
        factor: settings.indicator.supertrend.factor,
    };

    let setting_imacd: SettingMacd = SettingMacd {
        fast_length: settings.indicator.macd.fast_length,
        slow_length: settings.indicator.macd.slow_length,
        signal_smooth: settings.indicator.macd.signal_smooth,
    };

    let suitable_direction: Option<[Direction; 2]> = {
        let dirs = &settings.order.suitable_position_direction;
        if dirs.is_empty() {
            None
        } else if dirs.len() != 2 {
            return Err("suitable_position_direction must have exactly 2 values".into());
        } else {
            Some([parse_direction(&dirs[0])?, parse_direction(&dirs[1])?])
        }
    };

    let same_entry_check: Option<Vec<SameEntryCheckType>> = {
        let checks = &settings.order.same_entry_check;
        if checks.is_empty() {
            None
        } else {
            Some(
                checks
                    .iter()
                    .map(|s| parse_same_entry_check_type(s))
                    .collect::<Result<Vec<_>, _>>()?,
            )
        }
    };

    let setting_order: EntryProtectionOrder = EntryProtectionOrder {
        use_protection_rules: settings.order.use_protection_rules,
        check_input_entry: settings.order.check_input_entry,
        check_position: settings.order.check_position,
        block_non_tp_entry: settings.order.block_non_tp_entry,
        block_non_sl_entry: settings.order.block_non_sl_entry,
        suitable_position_direction: suitable_direction,
        same_entry_check,
        past_entry_protection: settings.order.past_entry_protection,
    };

    let risk_reward = &settings.strategy.macd.risk_reward_radio_percentage;
    if risk_reward.len() != 2 {
        return Err("risk_reward_radio_percentage must have exactly 2 values".into());
    }
    let risk_reward_percentage: [Decimal; 2] = [
        Decimal::from_f64(risk_reward[0])
            .ok_or("Invalid risk_reward_radio_percentage[0] value in config")?,
        Decimal::from_f64(risk_reward[1])
            .ok_or("Invalid risk_reward_radio_percentage[1] value in config")?,
    ];

    let setting_macd: EntryProtectionMacd = EntryProtectionMacd {
        risk_reward_radio_percentage: risk_reward_percentage,
        use_protection_rules: settings.strategy.macd.use_protection_rules,
        protection_candle: parse_protection_candle(&settings.strategy.macd.protection_candle)?,
        trend_protection: settings.strategy.macd.trend_protection,
        side_protection: settings.strategy.macd.side_protection,
        zero_line_tolerance_protection: settings.strategy.macd.zero_line_tolerance_protection,
    };

    // -------- HTTP Client --------
    let client: Client = Client::new();

    debug!("Fetching chart data from Binance");

    // -------- Fetch Chart Data --------
    let chart_data: Vec<common::Kline> = get_binance_klines_spot(
        &client,
        symbol,
        timeframe,
        chart_data_limit,
        None,
        None,
        base_url,
    )
    .await
    .map_err(|e| {
        error!(?e, "Failed to fetch chart data from Binance");
        e
    })?;

    debug!(
        chart_data_len = chart_data.len(),
        "Chart data fetched successfully"
    );

    // -------- Run Backtest --------
    let positions: Positions = macd::backtest_macd(
        &chart_data,
        &setting_wf,
        &setting_atr,
        &setting_supertrend,
        &setting_imacd,
        &setting_macd,
        &setting_order,
        &account_status,
        symbol,
    )
    .map_err(|e| {
        error!(?e, "Backtest execution failed");
        e
    })?;

    trace!("Backtest completed successfully, printing results");

    // -------- Print Results --------
    let mut balance_change: Decimal = Decimal::ZERO;
    let mut total_open: usize = 0;
    let mut total_close: usize = 0;
    let mut total_fail: usize = 0;
    let mut total_tp: usize = 0;
    let mut total_sl: usize = 0;

    // Deactive Positions
    println!("Deactive Positions");
    println!("===========================================");
    println!(
        "<index>) <status> <open_time> <close_time>  <entry_price> <tp_price> <sl_price> <quantity>  <pnl>"
    );
    for (index, position) in positions.deactive_positions.iter().enumerate() {
        let pnl: Decimal = if position.unrealized_pnl > Decimal::ZERO {
            position.unrealized_pnl
        } else {
            position.realized_pnl
        };

        balance_change += pnl;
        match position.status {
            common::PositionResult::Pending => {}
            common::PositionResult::Open => total_open += 1,
            common::PositionResult::Tp => total_tp += 1,
            common::PositionResult::Sl => total_sl += 1,
            common::PositionResult::Close => total_close += 1,
            common::PositionResult::Fail => total_fail += 1,
            common::PositionResult::OpenFail => total_fail += 1,
            common::PositionResult::CloseFail => total_fail += 1,
        }

        println!(
            "{}) {} {} {}  {} {} {} {}  {}",
            index,
            position.status,
            position
                .open_time
                .map(|d| d.to_string())
                .unwrap_or_else(|| String::from("position_not_open")),
            position
                .close_time
                .map(|d| d.to_string())
                .unwrap_or_else(|| match position.open_time {
                    Some(_) => String::from("position_open"),
                    None => String::from("position_not_open"),
                }),
            position.entry_price,
            position
                .tp_price
                .map(|d| d.to_string())
                .unwrap_or_else(|| String::from("no_tp")),
            position
                .sl_price
                .map(|d| d.to_string())
                .unwrap_or_else(|| String::from("no_tp")),
            position.quantity,
            pnl
        )
    }
    println!();

    // Active Positions
    println!("Active Positions");
    println!("===========================================");
    println!(
        "<index>) <status> <open_time> <close_time>  <entry_price> <tp_price> <sl_price> <quantity>  <pnl>"
    );
    for (index, position) in positions.active_positions.iter().enumerate() {
        let pnl: Decimal = if position.unrealized_pnl > Decimal::ZERO {
            position.unrealized_pnl
        } else {
            position.realized_pnl
        };

        balance_change += pnl;
        match position.status {
            common::PositionResult::Pending => {}
            common::PositionResult::Open => total_open += 1,
            common::PositionResult::Tp => total_tp += 1,
            common::PositionResult::Sl => total_sl += 1,
            common::PositionResult::Close => total_close += 1,
            common::PositionResult::Fail => total_fail += 1,
            common::PositionResult::OpenFail => total_fail += 1,
            common::PositionResult::CloseFail => total_fail += 1,
        }

        println!(
            "{}) {} {} {}  {} {} {} {}  {}",
            index,
            position.status,
            position
                .open_time
                .map(|d| d.to_string())
                .unwrap_or_else(|| String::from("position_not_open")),
            position
                .close_time
                .map(|d| d.to_string())
                .unwrap_or_else(|| match position.open_time {
                    Some(_) => String::from("position_open"),
                    None => String::from("position_not_open"),
                }),
            position.entry_price,
            position
                .tp_price
                .map(|d| d.to_string())
                .unwrap_or_else(|| String::from("no_tp")),
            position
                .sl_price
                .map(|d| d.to_string())
                .unwrap_or_else(|| String::from("no_tp")),
            position.quantity,
            pnl
        )
    }
    println!();

    println!("Positions Results");
    println!("===========================================");
    println!("Total Balance Change: {}", balance_change);
    println!(
        "Total Positions: {}",
        positions.active_positions.len() + positions.deactive_positions.len()
    );
    println!(
        "Number of Active Position: {}",
        positions.active_positions.len()
    );
    println!(
        "Number of Deactive Position: {}",
        positions.deactive_positions.len()
    );
    println!("Total Open Position: {}", total_open);
    println!("Total Close Position: {}", total_close);
    println!("Total Fail Position: {}", total_fail);
    println!("Total TP Position: {}", total_tp);
    println!("Total SL Position: {}", total_sl);

    Ok(())
}
