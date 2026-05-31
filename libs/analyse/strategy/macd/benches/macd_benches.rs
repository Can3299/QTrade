#![feature(test)]

extern crate test;
use test::Bencher;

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

fn make_chart(size: usize) -> Vec<Kline> {
    (0..size)
        .map(|i| {
            let base = 100.0 + (i as f64).sin() * 10.0;
            make_kline(i as u64, base, base + 3.0, base - 3.0, base + 1.0)
        })
        .collect()
}

use macd::{EntryProtectionMacd, ProtectionCandle, find_entry_macd};
use qtrade_indicators::{
    moving_average_convergence_divergence::MacdData,
    supertrend::{SupertrendData, TrendType},
    williams_fractals::WFData,
};
use rust_decimal::dec;

#[cfg(feature = "strategy_test")]
mod backtest_benches {
    use super::*;
    use macd::backtest_macd;
    use order::{AccountStatus, EntryProtectionOrder, RiskCalculationUnit};
    use qtrade_indicators::{
        average_true_range::{SettingAtr, SmoothEngine},
        moving_average_convergence_divergence::SettingMacd,
        supertrend::SettingSupertrend,
        williams_fractals::SettingWf,
    };

    #[bench]
    fn bench_backtest_macd_100_candles(b: &mut Bencher) {
        let chart = make_chart(100);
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
        b.iter(|| {
            let _ = backtest_macd(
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
        });
    }

    #[bench]
    fn bench_backtest_macd_500_candles(b: &mut Bencher) {
        let chart = make_chart(500);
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
        b.iter(|| {
            let _ = backtest_macd(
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
        });
    }

    #[bench]
    fn bench_backtest_macd_1000_candles(b: &mut Bencher) {
        let chart = make_chart(1000);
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
        b.iter(|| {
            let _ = backtest_macd(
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
        });
    }
}

fn make_macd_data(len: usize) -> Vec<MacdData> {
    (0..len)
        .map(|i| {
            let h = if i < 10 { -1.0 } else { 1.0 };
            MacdData {
                macd_line: h * 2.0,
                signal_line: h * 1.5,
                histogram: if i < 9 {
                    -0.5
                } else if i == 9 {
                    -0.05
                } else {
                    0.3
                },
            }
        })
        .collect()
}

#[bench]
fn bench_find_entry_macd_100_candles(b: &mut Bencher) {
    let chart = make_chart(100);
    let macd = make_macd_data(100);
    let supertrend: Vec<SupertrendData> = (0..100)
        .map(|_| SupertrendData {
            trend: TrendType::Up,
            upper_band: 150.0,
            lower_band: 50.0,
        })
        .collect();
    let fractal: Vec<WFData> = (0..100)
        .map(|i| WFData {
            fractal_high: i % 3 == 0,
            fractal_low: i % 2 == 0,
        })
        .collect();
    let setting = EntryProtectionMacd {
        risk_reward_radio_percentage: [dec!(1.0), dec!(2.0)],
        use_protection_rules: false,
        protection_candle: ProtectionCandle::LastCandle,
        trend_protection: false,
        side_protection: false,
        zero_line_tolerance_protection: None,
    };
    b.iter(|| {
        let _ = find_entry_macd(&chart, &macd, &supertrend, &fractal, &None, &setting);
    });
}

#[bench]
fn bench_find_entry_macd_1000_candles(b: &mut Bencher) {
    let chart = make_chart(1000);
    let macd = make_macd_data(1000);
    let supertrend: Vec<SupertrendData> = (0..1000)
        .map(|_| SupertrendData {
            trend: TrendType::Up,
            upper_band: 150.0,
            lower_band: 50.0,
        })
        .collect();
    let fractal: Vec<WFData> = (0..1000)
        .map(|i| WFData {
            fractal_high: i % 3 == 0,
            fractal_low: i % 2 == 0,
        })
        .collect();
    let setting = EntryProtectionMacd {
        risk_reward_radio_percentage: [dec!(1.0), dec!(2.0)],
        use_protection_rules: false,
        protection_candle: ProtectionCandle::LastCandle,
        trend_protection: false,
        side_protection: false,
        zero_line_tolerance_protection: None,
    };
    b.iter(|| {
        let _ = find_entry_macd(&chart, &macd, &supertrend, &fractal, &None, &setting);
    });
}
