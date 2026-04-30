use binance::get_binance_klines_spot;
use common::{Direction, Kline};
// use core::fmt;
use indicator::{
    average_true_range::SettingAtr, moving_average_convergence_divergence::SettingMacd,
    supertrend::SettingSupertrend, williams_fractals::SettingWf,
};
use macd::EntryProtectionMacd;
use order::Positions;
use order::{AccountStatus, EntryProtectionOrder, SameEntryCheckType};
use reqwest::Client;
use rust_decimal::{Decimal, dec};
use std::collections::VecDeque;
use std::env;
use tracing::{error, info, level_filters::LevelFilter};

// enum IndicatorType {
//     Indicator(indicator::Indicator),
//     Strategy(strategy::Strategy),
// }

// struct AppConfig {
//     indicator: Vec<IndicatorType>,
//     account_status: AccountStatus,
// }

// #[derive(Debug)]
// enum ConfigError {
//     MissingVar(String),
//     InvalidFormat(String, String),
// }

// impl fmt::Display for ConfigError {
//     fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
//         match self {
//             ConfigError::MissingVar(var) => write!(f, "Environment variable not found: {}", var),
//             ConfigError::InvalidFormat(var, val) => {
//                 write!(f, "Invalid format for {}: {}", var, val)
//             }
//         }
//     }
// }

// impl error::Error for ConfigError {}

// impl AppConfig {
//     fn from_env() -> Result<Self, ConfigError> {
//         Ok(Self {
//             indicator:
//             {
//                 let env_name: &str = "INDICATOR";
//                 let mut indicators: Vec<IndicatorType> = Vec::new();

//                 let raw_val: String = env::var(&env_name)
//                     .map_err(|_| ConfigError::MissingVar(env_name.to_string()))?;
//                 for val in raw_val.split_whitespace().collect::<Vec<_>>() {
//                     val.parse::<indicator::Indicator>()
//                         .map(IndicatorType::Indicator)
//                         .or_else(|_| {
//                             val.parse::<strategy::Strategy>()
//                                 .map(IndicatorType::Strategy)
//                         });
//                 }

//                 indicators
//             },
//             account_status: AccountStatus {
//                 balance: {
//                     let env_name: &str = "ACCOUNT_BALANCE";

//                     let raw_val: String = env::var(env_name)
//                         .map_err(|_| ConfigError::MissingVar(env_name.to_string()))?;
//                     let balance: Decimal = Decimal::from_str(&env_name)
//                         .map_err(|_| ConfigError::InvalidFormat(env_name.to_string(), raw_val))?;

//                     balance
//                 },
//                 margin: {
//                     let env_name: &str = "ACCOUNT_MARGIN";

//                     let raw_val: String = env::var(env_name)
//                         .map_err(|_| ConfigError::MissingVar(env_name.to_string()))?;
//                     let margin: Decimal = Decimal::from_str(&raw_val)
//                         .map_err(|_| ConfigError::InvalidFormat(env_name.to_string(), raw_val))?;

//                     margin
//                 },
//                 quantity_step_size: {
//                     let env_name: &str = "ACCOUNT_QUANTITY_STEP_SIZE";

//                     let raw_val: String = env::var(env_name)
//                         .map_err(|_| ConfigError::MissingVar(env_name.to_string()))?;
//                     let quantity_step_size: Decimal = Decimal::from_str(&raw_val)
//                         .map_err(|_| ConfigError::InvalidFormat(env_name.to_string(), raw_val))?;

//                     quantity_step_size
//                 },
//                 insufficient_full_margin: {
//                     let env_name: &str = "ACCOUNT_INSUFFICIENT_FULL_MARGIN";

//                     let raw_val: String = env::var(env_name)
//                         .map_err(|_| ConfigError::MissingVar(env_name.to_string()))?;
//                     match raw_val.to_lowercase().as_str() {
//                         "true" => true,
//                         "false" => false,
//                         _ => return Err(ConfigError::InvalidFormat(env_name.to_string(), raw_val)),
//                     }
//                 },
//                 risk_calculation_unit: {
//                     let env_name: &str = "ACCOUNT_RISK_CALCULATION_UNIT";

//                     let raw_val: String = env::var(env_name)
//                         .map_err(|_| ConfigError::MissingVar(env_name.to_string()))?;
//                     match raw_val.to_lowercase().as_str() {
//                         "balance" => order::RiskCalculationUnit::Balance,
//                         "margin" => order::RiskCalculationUnit::Margin,
//                         _ => return Err(ConfigError::InvalidFormat(env_name.to_string(), raw_val)),
//                     }
//                 },
//             },
//         })
//     }
// }

#[tokio::main]
async fn main() {
    let log_level: LevelFilter;
    if let Ok(level) = env::var("LOG_LEVEL") {
        match level.to_uppercase().as_str() {
            "OFF" => log_level = LevelFilter::OFF,
            "TRACE" => log_level = LevelFilter::TRACE,
            "DEBUG" => log_level = LevelFilter::DEBUG,
            "INFO" => log_level = LevelFilter::INFO,
            "WARN" => log_level = LevelFilter::WARN,
            "ERROR" => log_level = LevelFilter::ERROR,
            _ => {
                eprintln!(
                    "Log level is not suitable use: \"OFF\" \"TRACE\" \"DEBUG\" \"INFO\" \"WARN\" \"ERROR\""
                );
                std::process::exit(exit_code::USER_INPUT);
            }
        }
    } else {
        log_level = LevelFilter::INFO;
    }
    tracing_subscriber::fmt().with_max_level(log_level).init();

    info!("Loading environment configurations");
    // let app_config: AppConfig = match AppConfig::from_env() {
    //     Ok(config) => config,
    //     Err(e) => {
    //         error!(
    //             ?e,
    //             "An error occurred while retrieving data from environment variables: "
    //         );
    //         std::process::exit(exit_code::USER_INPUT);
    //     }
    // };

    // Create HTTP Client
    let client: Client = Client::new();
    let positions: Positions = Positions {
        active_positions: VecDeque::new(),
        deactive_positions: VecDeque::new(),
    };

    let symbol: &str = "BTCUSDC";
    let timeframe: binance::KlinesInterval = binance::KlinesInterval::Min5;
    let account_status: AccountStatus = AccountStatus {
        balance: dec!(100.0),
        margin: dec!(100.0),
        quantity_step_size: dec!(0.00001),
        insufficient_full_margin: true,
        risk_calculation_unit: order::RiskCalculationUnit::Balance,
    };
    let setting_order: EntryProtectionOrder = EntryProtectionOrder {
        use_protection_rules: true,
        check_input_entry: true,
        check_position: true,
        block_non_tp_entry: true,
        block_non_sl_entry: true,
        suitable_position_direction: Some([Direction::Long, Direction::Long]),
        same_entry_check: Some(vec![
            SameEntryCheckType::AnalizedCandleOpenTime,
            SameEntryCheckType::AnalizedCandleCloseTime,
        ]),
        past_entry_protection: Some(4),
    };
    // Strategy
    let setting_macd: EntryProtectionMacd = EntryProtectionMacd {
        risk_reward_radio_percentage: [dec!(1.0), dec!(2.0)],
        use_protection_rules: true,
        protection_candle: macd::ProtectionCandle::LastCandle,
        trend_protection: true,
        side_protection: true,
        zero_line_tolerance_protection: Some(40.0),
    };
    // Indicator
    let setting_wf: SettingWf = SettingWf { factor: 1 };
    let setting_atr: SettingAtr = SettingAtr {
        period: 14,
        smooth_engine: indicator::average_true_range::SmoothEngine::SMA,
    };
    let setting_supertrend: SettingSupertrend = SettingSupertrend { factor: 3.0 };
    let setting_imacd: SettingMacd = SettingMacd {
        fast_length: 12,
        slow_length: 26,
        signal_smooth: 9,
    };

    let chart_data: Vec<Kline> =
        match get_binance_klines_spot(&client, symbol, timeframe, Some(1000), None, None).await {
            Ok(data) => data,
            Err(e) => {
                error!("Can not get Chart Data: {}", e);
                std::process::exit(exit_code::USER_INPUT);
            }
        };

    let positions: Positions = match macd::backtest_macd(
        &chart_data,
        &setting_wf,
        &setting_atr,
        &setting_supertrend,
        &setting_imacd,
        &setting_macd,
        &setting_order,
        &account_status,
    ) {
        Ok(result) => result,
        Err(e) => {
            error!("Can not make Backtest: {}", e);
            std::process::exit(exit_code::USER_INPUT);
        }
    };

    // Print Results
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
        "<index>) <open_time> <close_time>  <status> <entry_price> <tp_price> <sl_price>  <pnl>"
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
            "{}) {} {}  {} {} {} {}  {}",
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
            pnl
        )
    }
    println!();

    // Active Positions
    println!("Active Positions");
    println!("===========================================");
    println!(
        "<index>) <open_time> <close_time>  <status> <entry_price> <tp_price> <sl_price>  <pnl>"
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
            "{}) {} {}  {} {} {} {}  {}",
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
