use std::{collections::VecDeque, env, thread, time::Duration};

use binance::get_binance_klines_spot;
use common::{Direction, Kline};
use indicator::{
    average_true_range::{SettingAtr, calculate_atr},
    median_price::calculate_median_price,
    moving_average_convergence_divergence::{SettingMacd, calculate_macd},
    supertrend::{SettingSupertrend, calculate_supertrend},
    williams_fractals::{SettingWf, calculate_wf},
};
use macd::{EntryProtectionMacd, backtest_macd, find_entry_macd};
use order::{
    AccountStatus, EntryProtectionOrder, Position, Positions, SameEntryCheckType, check_position,
    open_position,
};
use reqwest::Client;
use rust_decimal::Decimal;
use tracing::{level_filters::LevelFilter, warn};
use tracing_subscriber;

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
                std::process::exit(1);
            }
        }
    } else {
        log_level = LevelFilter::INFO;
    }
    tracing_subscriber::fmt().with_max_level(log_level).init();

    // Create HTTP Client
    let client: Client = Client::new();
    let mut positions: Positions = Positions {
        active_positions: VecDeque::new(),
        deactive_positions: VecDeque::new(),
    };

    let account_status: AccountStatus = AccountStatus {
        balance: Decimal::new(1000, 1),         // 100.0
        margin: Decimal::new(1000, 1),          // 100.0
        quantity_step_size: Decimal::new(1, 2), // 0.01
        insufficient_full_margin: true,
        risk_calculation_unit: order::RiskCalculationUnit::Balance,
    };
    let order_setting: EntryProtectionOrder = EntryProtectionOrder {
        use_protection_rules: true,
        check_input_entry: true,
        check_position: true,
        block_non_tp_entry: true,
        block_non_sl_entry: true,
        suitable_position_direction: Some([Direction::Long, Direction::Short]),
        same_entry_check_type: Some(vec![
            SameEntryCheckType::AnalizedCandeOpenTime,
            SameEntryCheckType::AnalizedCandeCloseTime,
        ]),
        past_entry_protection: Some(4),
    };
    // Strategy
    let macd_setting: EntryProtectionMacd = EntryProtectionMacd {
        risk_reward_radio: [1.0, 2.0],
        use_protection_rules: true,
        protection_candle: macd::ProtectionCandle::LastCandle,
        trend_protection: true,
        side_protection: true,
        zero_line_tolerance_protection: Some(5.0),
    };
    // Indicator
    let wf_setting: SettingWf = SettingWf { factor: 1 };
    let atr_setting: SettingAtr = SettingAtr {
        period: 14,
        smooth_engine: indicator::average_true_range::SmoothEngine::SMA,
    };
    let supertrend_setting = SettingSupertrend { factor: 3.0 };
    let imacd_setting = SettingMacd {
        fast_length: 12,
        slow_length: 26,
        signal_smooth: 9,
    };

    // Get Chart Data
    let chart_data: Vec<Kline> = match get_binance_klines_spot(
        &client,
        "btcusdc",
        binance::KlinesInterval::Min5,
        Some(1000),
        None,
        None,
    )
    .await
    {
        Ok(data) => data,
        Err(e) => {
            warn!("Get Chart Data Warn: {}", e.to_string());
            return;
        }
    };

    positions = match backtest_macd(
        &chart_data,
        &wf_setting,
        &atr_setting,
        &supertrend_setting,
        &imacd_setting,
        &macd_setting,
        &order_setting,
        &account_status,
    ) {
        Ok(positions) => positions,
        Err(e) => {
            warn!("Backtest Warn: {}", e.to_string());
            return;
        }
    };

    // let mut positions: Positions = Positions {
    //     active_positions: VecDeque::new(),
    //     deactive_positions: VecDeque::new(),
    // };
    // let mut last_entry: Option<Position> = None;

    // loop {
    //     thread::sleep(Duration::from_secs(30));
    //     println!("Loop Started");

    //     let chart_data: Vec<Kline> = match get_binance_klines_spot(
    //         &client,
    //         "btcusdc",
    //         binance::KlinesInterval::Min5,
    //         Some(1000),
    //         None,
    //         None,
    //     )
    //     .await
    //     {
    //         Ok(data) => data,
    //         Err(e) => {
    //             warn!("Get Chart Data Warn: {}", e.to_string());
    //             continue;
    //         }
    //     };

    //     // Custom Chart Data
    //     let candle_close: Vec<f64> = chart_data.iter().map(|c| c.close).collect();
    //     let candle_high: Vec<f64> = chart_data.iter().map(|c| c.high).collect();
    //     let candle_low: Vec<f64> = chart_data.iter().map(|c| c.low).collect();

    //     // Indicators
    //     let median_price_data: Vec<f64> = match calculate_median_price(&candle_high, &candle_low) {
    //         Ok(median_price) => median_price,
    //         Err(e) => {
    //             warn!("Calculate Median Price Warn: {}", e.to_string());
    //             continue;
    //         }
    //     };
    //     let atr_data: Vec<f64> = match calculate_atr(
    //         &candle_close,
    //         &candle_high,
    //         &candle_low,
    //         &SettingAtr {
    //             period: 14,
    //             smooth_engine: indicator::average_true_range::SmoothEngine::SMA,
    //         },
    //     ) {
    //         Ok(atr) => atr,
    //         Err(e) => {
    //             warn!("Calculate ATR Warn: {}", e.to_string());
    //             continue;
    //         }
    //     };
    //     let supertrend_data = match calculate_supertrend(
    //         &candle_close,
    //         &median_price_data,
    //         &atr_data,
    //         &SettingSupertrend { factor: 3.0 },
    //     ) {
    //         Ok(supertrend) => supertrend,
    //         Err(e) => {
    //             warn!("Calculate Supertrend Warn: {}", e.to_string());
    //             continue;
    //         }
    //     };
    //     let macd_data = match calculate_macd(
    //         &candle_close,
    //         &SettingMacd {
    //             fast_length: 12,
    //             slow_length: 26,
    //             signal_smooth: 9,
    //         },
    //     ) {
    //         Ok(macd) => macd,
    //         Err(e) => {
    //             warn!("Calculate MACD Warn: {}", e.to_string());
    //             continue;
    //         }
    //     };
    //     let fractal_data = match calculate_wf(&candle_high, &candle_low, &SettingWf { factor: 1 }) {
    //         Ok(fractal) => fractal,
    //         Err(e) => {
    //             warn!("Calculate Fractal Warn: {}", e.to_string());
    //             continue;
    //         }
    //     };

    //     // Check New Entrys
    //     let new_entry: Vec<Position> = match find_entry_macd(
    //         &chart_data,
    //         &macd_data,
    //         &supertrend_data,
    //         &fractal_data,
    //         &last_entry,
    //         &EntryProtectionMacd {
    //             risk_reward_radio: [1.0, 2.0],
    //             use_protection_rules: true,
    //             protection_candle: macd::ProtectionCandle::LastCandle,
    //             trend_protection: true,
    //             side_protection: true,
    //             zero_line_tolerance_protection: Some(5.0),
    //         },
    //     ) {
    //         Ok(smacd) => smacd,
    //         Err(e) => {
    //             warn!("Find Entry MACD Warn: {}", e.to_string());
    //             continue;
    //         }
    //     };
    //     if let Some(entry) = new_entry.last().cloned() {
    //         last_entry = Some(entry);
    //     }

    //     // Check Entrys
    //     positions.active_positions =
    //         match open_position(&chart_data, &new_entry, &order_setting, &account_status) {
    //             Ok(positions) => VecDeque::from(positions),
    //             Err(e) => {
    //                 warn!("Open Position Warn: {}", e.to_string());
    //                 continue;
    //             }
    //         };

    //     match check_position(&mut positions, &chart_data) {
    //         Ok(closed_positions) => VecDeque::from(closed_positions),
    //         Err(e) => {
    //             warn!("Check Position Warn: {}", e.to_string());
    //             continue;
    //         }
    //     };

    //     // Open Real Position

    // Print
    println!("|| Active Positions: ");
    for active_position in &positions.active_positions {
        println!("| Position id: {}", active_position.id);
        println!(" Position symbol: {}", active_position.symbol);
        // println!(" Position exchange: {}", active_position.exchange);
        println!(" Position quantity: {}", active_position.quantity);
        println!(" Position entry_price: {}", active_position.entry_price);
        println!(
            " Position tp_price: {}",
            active_position
                .tp_price
                .map_or("None".into(), |v| v.to_string())
        );
        println!(
            " Position sl_price: {}",
            active_position
                .sl_price
                .map_or("None".into(), |v| v.to_string())
        );
        println!(
            " Position exit_price: {}",
            active_position
                .exit_price
                .map_or("None".into(), |v| v.to_string())
        );
        println!(" Position create_time: {}", active_position.create_time);
        println!(
            " Position open_time: {}",
            active_position
                .open_time
                .map_or("None".into(), |v| v.to_string())
        );
        println!(
            " Position close_time: {}",
            active_position
                .close_time
                .map_or("None".into(), |v| v.to_string())
        );
    }

    println!("|| Deactive Positions: ");
    for active_position in &positions.deactive_positions {
        println!("| Position id: {}", active_position.id);
        println!(" Position symbol: {}", active_position.symbol);
        // println!(" Position exchange: {}", active_position.exchange);
        println!(" Position quantity: {}", active_position.quantity);
        println!(" Position entry_price: {}", active_position.entry_price);
        println!(
            " Position tp_price: {}",
            active_position
                .tp_price
                .map_or("None".into(), |v| v.to_string())
        );
        println!(
            " Position sl_price: {}",
            active_position
                .sl_price
                .map_or("None".into(), |v| v.to_string())
        );
        println!(
            " Position exit_price: {}",
            active_position
                .exit_price
                .map_or("None".into(), |v| v.to_string())
        );
        println!(" Position create_time: {}", active_position.create_time);
        println!(
            " Position open_time: {}",
            active_position
                .open_time
                .map_or("None".into(), |v| v.to_string())
        );
        println!(
            " Position close_time: {}",
            active_position
                .close_time
                .map_or("None".into(), |v| v.to_string())
        );
    }

    // }
}
