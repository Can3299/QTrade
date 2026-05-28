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
use rust_decimal::prelude::FromPrimitive;
use rust_decimal::Decimal;
use std::env;
use std::process;
use tracing::{error, info, level_filters::LevelFilter};

fn parse_timeframe(s: &str) -> binance::KlinesInterval {
    match s {
        "Sec1" => binance::KlinesInterval::Sec1,
        "Min1" => binance::KlinesInterval::Min1,
        "Min3" => binance::KlinesInterval::Min3,
        "Min5" => binance::KlinesInterval::Min5,
        "Min15" => binance::KlinesInterval::Min15,
        "Min30" => binance::KlinesInterval::Min30,
        "Hour1" => binance::KlinesInterval::Hour1,
        "Hour2" => binance::KlinesInterval::Hour2,
        "Hour4" => binance::KlinesInterval::Hour4,
        "Hour6" => binance::KlinesInterval::Hour6,
        "Hour8" => binance::KlinesInterval::Hour8,
        "Hour12" => binance::KlinesInterval::Hour12,
        "Day1" => binance::KlinesInterval::Day1,
        "Day3" => binance::KlinesInterval::Day3,
        "Week1" => binance::KlinesInterval::Week1,
        "Month1" => binance::KlinesInterval::Month1,
        _ => {
            eprintln!(
                "Invalid timeframe: \"{}\". Valid values: Sec1, Min1, Min3, Min5, \
                 Min15, Min30, Hour1, Hour2, Hour4, Hour6, Hour8, Hour12, Day1, Day3, Week1, Month1",
                s
            );
            process::exit(exit_code::USER_INPUT);
        }
    }
}

fn parse_direction(s: &str) -> Direction {
    match s {
        "Long" => Direction::Long,
        "Short" => Direction::Short,
        _ => {
            eprintln!(
                "Invalid direction: \"{}\". Valid values: Long, Short",
                s
            );
            process::exit(exit_code::USER_INPUT);
        }
    }
}

fn parse_risk_calculation_unit(s: &str) -> RiskCalculationUnit {
    match s {
        "Balance" => RiskCalculationUnit::Balance,
        "Margin" => RiskCalculationUnit::Margin,
        _ => {
            eprintln!(
                "Invalid risk_calculation_unit: \"{}\". Valid values: Balance, Margin",
                s
            );
            process::exit(exit_code::USER_INPUT);
        }
    }
}

fn parse_smooth_engine(s: &str) -> SmoothEngine {
    match s {
        "SMA" => SmoothEngine::SMA,
        "SMMA" => SmoothEngine::SMMA,
        "EMA" => SmoothEngine::EMA,
        "RMA" => SmoothEngine::RMA,
        "WMA" => SmoothEngine::WMA,
        _ => {
            eprintln!(
                "Invalid smooth_engine: \"{}\". Valid values: SMA, SMMA, EMA, RMA, WMA",
                s
            );
            process::exit(exit_code::USER_INPUT);
        }
    }
}

fn parse_protection_candle(s: &str) -> ProtectionCandle {
    match s {
        "AnalyzedCandle" => ProtectionCandle::AnalyzedCandle,
        "EntryCandle" => ProtectionCandle::EntryCandle,
        "LastCandle" => ProtectionCandle::LastCandle,
        _ => {
            eprintln!(
                "Invalid protection_candle: \"{}\". Valid values: AnalyzedCandle, EntryCandle, LastCandle",
                s
            );
            process::exit(exit_code::USER_INPUT);
        }
    }
}

fn parse_same_entry_check_type(s: &str) -> SameEntryCheckType {
    match s {
        "Symbol" => SameEntryCheckType::Symbol,
        "Exchange" => SameEntryCheckType::Exchange,
        "Direction" => SameEntryCheckType::Direction,
        "OrderType" => SameEntryCheckType::OrderType,
        "Status" => SameEntryCheckType::Status,
        "EntryPrice" => SameEntryCheckType::EntryPrice,
        "TpPrice" => SameEntryCheckType::TpPrice,
        "SlPrice" => SameEntryCheckType::SlPrice,
        "RiskRerwardRatio" => SameEntryCheckType::RiskRerwardRatio,
        "CreateTime" => SameEntryCheckType::CreateTime,
        "OpenTime" => SameEntryCheckType::OpenTime,
        "EnteryCandleOpenTime" => SameEntryCheckType::EnteryCandleOpenTime,
        "EnteryCandleCloseTime" => SameEntryCheckType::EnteryCandleCloseTime,
        "AnalizedCandleOpenTime" => SameEntryCheckType::AnalizedCandleOpenTime,
        "AnalizedCandleCloseTime" => SameEntryCheckType::AnalizedCandleCloseTime,
        "StrategyName" => SameEntryCheckType::StrategyName,
        "PositionReason" => SameEntryCheckType::PositionReason,
        "PositionNote" => SameEntryCheckType::PositionNote,
        _ => {
            eprintln!("Invalid same_entry_check value: \"{}\"", s);
            process::exit(exit_code::USER_INPUT);
        }
    }
}

#[tokio::main]
async fn main() {
    // -------- Log Level --------
    let log_level = match env::var("LOG_LEVEL") {
        Ok(level) => match level.to_uppercase().as_str() {
            "OFF" => LevelFilter::OFF,
            "TRACE" => LevelFilter::TRACE,
            "DEBUG" => LevelFilter::DEBUG,
            "INFO" => LevelFilter::INFO,
            "WARN" => LevelFilter::WARN,
            "ERROR" => LevelFilter::ERROR,
            _ => {
                eprintln!(
                    "Log level is not suitable use: \"OFF\" \"TRACE\" \"DEBUG\" \"INFO\" \"WARN\" \"ERROR\""
                );
                process::exit(exit_code::USER_INPUT);
            }
        },
        Err(_) => LevelFilter::INFO,
    };
    tracing_subscriber::fmt().with_max_level(log_level).init();

    // -------- Load Configuration --------
    info!("Loading configuration from config/setting.toml and environment variables");

    let settings = match Settings::load() {
        Ok(s) => s,
        Err(e) => {
            error!(
                "Failed to load configuration: {}. \
                 Ensure config/setting.toml exists and is valid.",
                e
            );
            process::exit(exit_code::USER_INPUT);
        }
    };

    // -------- Parse Configuration Into Typed Structs --------
    let symbol: &str = &settings.backtest.symbol;
    let timeframe: binance::KlinesInterval = parse_timeframe(&settings.backtest.timeframe);
    let chart_data_limit: Option<u16> = Some(settings.backtest.kline_limit);
    let base_url: &str = &settings.binance.base_url;

    let account_status: AccountStatus = AccountStatus {
        balance: Decimal::from_f64(settings.account.balance)
            .expect("Invalid account.balance value in config"),
        margin: Decimal::from_f64(settings.account.margin)
            .expect("Invalid account.margin value in config"),
        quantity_step_size: Decimal::from_f64(settings.account.quantity_step_size)
            .expect("Invalid account.quantity_step_size value in config"),
        insufficient_full_margin: settings.account.insufficient_full_margin,
        risk_calculation_unit: parse_risk_calculation_unit(
            &settings.account.risk_calculation_unit,
        ),
    };

    let setting_wf: SettingWf = SettingWf {
        factor: settings.indicator.wf.factor,
    };

    let setting_atr: SettingAtr = SettingAtr {
        period: settings.indicator.atr.period,
        smooth_engine: parse_smooth_engine(&settings.indicator.atr.smooth_engine),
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
            eprintln!(
                "suitable_position_direction must have exactly 2 values, got {}",
                dirs.len()
            );
            process::exit(exit_code::USER_INPUT);
        } else {
            Some([parse_direction(&dirs[0]), parse_direction(&dirs[1])])
        }
    };

    let same_entry_check: Option<Vec<SameEntryCheckType>> = {
        let checks = &settings.order.same_entry_check;
        if checks.is_empty() {
            None
        } else {
            Some(checks.iter().map(|s| parse_same_entry_check_type(s)).collect())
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
        eprintln!(
            "risk_reward_radio_percentage must have exactly 2 values, got {}",
            risk_reward.len()
        );
        process::exit(exit_code::USER_INPUT);
    }
    let risk_reward_percentage: [Decimal; 2] = [
        Decimal::from_f64(risk_reward[0])
            .expect("Invalid risk_reward_radio_percentage[0] value in config"),
        Decimal::from_f64(risk_reward[1])
            .expect("Invalid risk_reward_radio_percentage[1] value in config"),
    ];

    let setting_macd: EntryProtectionMacd = EntryProtectionMacd {
        risk_reward_radio_percentage: risk_reward_percentage,
        use_protection_rules: settings.strategy.macd.use_protection_rules,
        protection_candle: parse_protection_candle(
            &settings.strategy.macd.protection_candle,
        ),
        trend_protection: settings.strategy.macd.trend_protection,
        side_protection: settings.strategy.macd.side_protection,
        zero_line_tolerance_protection: settings
            .strategy
            .macd
            .zero_line_tolerance_protection,
    };

    // -------- HTTP Client --------
    let client: Client = Client::new();

    // -------- Fetch Chart Data --------
    let chart_data: Vec<common::Kline> = match get_binance_klines_spot(
        &client,
        symbol,
        timeframe,
        chart_data_limit,
        None,
        None,
        base_url,
    )
    .await
    {
        Ok(data) => data,
        Err(e) => {
            error!("Can not get Chart Data: {}", e);
            process::exit(exit_code::USER_INPUT);
        }
    };

    // -------- Run Backtest --------
    let positions: Positions = match macd::backtest_macd(
        &chart_data,
        &setting_wf,
        &setting_atr,
        &setting_supertrend,
        &setting_imacd,
        &setting_macd,
        &setting_order,
        &account_status,
        symbol,
    ) {
        Ok(result) => result,
        Err(e) => {
            error!("Can not make Backtest: {}", e);
            process::exit(exit_code::USER_INPUT);
        }
    };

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
}
