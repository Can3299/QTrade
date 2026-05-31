#![feature(test)]

extern crate test;
use std::collections::VecDeque;
use test::Bencher;

use common::{Direction, Exchange, Kline, OrderType, PositionResult};
use order::{
    AccountStatus, EntryProtectionOrder, Position, PositionFees, Positions, RiskCalculationUnit,
    SameEntryCheckType, check_position, get_positions_status, open_position,
};
use rust_decimal::Decimal;
use rust_decimal::prelude::FromPrimitive;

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
            let base = 100.0 + i as f64;
            make_kline(i as u64, base, base + 3.0, base - 3.0, base + 1.0)
        })
        .collect()
}

fn dec_from_f64(v: f64) -> Decimal {
    Decimal::from_f64(v).unwrap()
}

fn make_position(
    id: &str,
    direction: Direction,
    entry: f64,
    tp: Option<f64>,
    sl: Option<f64>,
    entry_candle_idx: usize,
) -> Position {
    Position {
        id: id.to_string(),
        symbol: "BTCUSDT".to_string(),
        exchange: Exchange::PaperTrading,
        direction,
        order_type: OrderType::Market,
        status: PositionResult::Open,
        leverage: 0,
        quantity: Some(dec_from_f64(1.0)),
        entry_price: dec_from_f64(entry),
        tp_price: tp.map(dec_from_f64),
        sl_price: sl.map(dec_from_f64),
        exit_price: None,
        fees: PositionFees::default(),
        risk_reward_ratio: Some([dec_from_f64(0.01), dec_from_f64(0.02)]),
        realized_pnl: Decimal::ZERO,
        unrealized_pnl: Decimal::ZERO,
        create_time: 0,
        open_time: Some(0),
        close_time: None,
        entry_candle: Some(make_kline(
            entry_candle_idx as u64,
            100.0,
            103.0,
            97.0,
            101.0,
        )),
        analyzed_candle: None,
        exit_candle: None,
        strategy_name: "S_MACD".to_string(),
        position_reason: String::new(),
        position_note: String::new(),
    }
}

fn make_account() -> AccountStatus {
    AccountStatus {
        balance: dec_from_f64(100000.0),
        margin: dec_from_f64(100000.0),
        quantity_step_size: dec_from_f64(0.001),
        insufficient_full_margin: false,
        risk_calculation_unit: RiskCalculationUnit::Balance,
    }
}

fn make_setting() -> EntryProtectionOrder {
    EntryProtectionOrder {
        use_protection_rules: false,
        check_input_entry: false,
        check_position: false,
        block_non_tp_entry: false,
        block_non_sl_entry: false,
        suitable_position_direction: None,
        same_entry_check: None,
        past_entry_protection: None,
    }
}

#[bench]
fn bench_open_position_1_entry(b: &mut Bencher) {
    let chart = make_chart(100);
    let entry = make_position("1", Direction::Long, 100.0, Some(120.0), Some(95.0), 0);
    let account = make_account();
    let setting = make_setting();
    b.iter(|| {
        let _ = open_position(&chart, std::slice::from_ref(&entry), &setting, &account);
    });
}

#[bench]
fn bench_open_position_10_entries(b: &mut Bencher) {
    let chart = make_chart(100);
    let account = make_account();
    let setting = make_setting();
    b.iter(|| {
        let entries: Vec<Position> = (0..10)
            .map(|i| {
                make_position(
                    &i.to_string(),
                    Direction::Long,
                    100.0,
                    Some(120.0 + i as f64),
                    Some(95.0),
                    i,
                )
            })
            .collect();
        let _ = open_position(&chart, &entries, &setting, &account);
    });
}

#[bench]
fn bench_open_position_with_protection_10_entries(b: &mut Bencher) {
    let chart = make_chart(100);
    let account = make_account();
    let setting = EntryProtectionOrder {
        use_protection_rules: true,
        check_input_entry: true,
        check_position: true,
        block_non_tp_entry: true,
        block_non_sl_entry: true,
        suitable_position_direction: Some([Direction::Long, Direction::Long]),
        same_entry_check: Some(vec![
            SameEntryCheckType::Direction,
            SameEntryCheckType::EntryPrice,
        ]),
        past_entry_protection: None,
    };
    b.iter(|| {
        let entries: Vec<Position> = (0..10)
            .map(|i| {
                make_position(
                    &i.to_string(),
                    Direction::Long,
                    100.0,
                    Some(120.0),
                    Some(95.0),
                    i,
                )
            })
            .collect();
        let _ = open_position(&chart, &entries, &setting, &account);
    });
}

#[bench]
fn bench_check_position_5_active_100_candles(b: &mut Bencher) {
    let chart = make_chart(100);
    let positions: VecDeque<Position> = (0..5)
        .map(|i| {
            make_position(
                &i.to_string(),
                Direction::Long,
                100.0,
                Some(200.0),
                Some(50.0),
                i,
            )
        })
        .collect();
    b.iter(|| {
        let mut ps = Positions {
            active_positions: positions.clone(),
            deactive_positions: VecDeque::new(),
        };
        let _ = check_position(&mut ps, &chart);
    });
}

#[bench]
fn bench_check_position_10_active_500_candles(b: &mut Bencher) {
    let chart = make_chart(500);
    let positions: VecDeque<Position> = (0..10)
        .map(|i| {
            make_position(
                &i.to_string(),
                Direction::Long,
                100.0,
                Some(200.0),
                Some(50.0),
                i,
            )
        })
        .collect();
    b.iter(|| {
        let mut ps = Positions {
            active_positions: positions.clone(),
            deactive_positions: VecDeque::new(),
        };
        let _ = check_position(&mut ps, &chart);
    });
}

#[bench]
fn bench_get_positions_status_10_positions(b: &mut Bencher) {
    let positions: VecDeque<Position> = (0..10)
        .map(|i| {
            let mut p = make_position(
                &i.to_string(),
                Direction::Long,
                100.0,
                Some(120.0),
                Some(95.0),
                0,
            );
            p.status = if i % 2 == 0 {
                PositionResult::Tp
            } else {
                PositionResult::Sl
            };
            p.realized_pnl = if i % 2 == 0 {
                dec_from_f64(10.0)
            } else {
                dec_from_f64(-5.0)
            };
            p
        })
        .collect();
    b.iter(|| {
        let ps = Positions {
            active_positions: VecDeque::new(),
            deactive_positions: positions.clone(),
        };
        let _ = get_positions_status(&ps);
    });
}

#[bench]
fn bench_get_positions_status_1000_positions(b: &mut Bencher) {
    let positions: VecDeque<Position> = (0..1000)
        .map(|i| {
            let mut p = make_position(
                &i.to_string(),
                Direction::Long,
                100.0,
                Some(120.0),
                Some(95.0),
                0,
            );
            p.status = if i % 2 == 0 {
                PositionResult::Tp
            } else {
                PositionResult::Sl
            };
            p.realized_pnl = if i % 2 == 0 {
                dec_from_f64(10.0)
            } else {
                dec_from_f64(-5.0)
            };
            p
        })
        .collect();
    b.iter(|| {
        let ps = Positions {
            active_positions: VecDeque::new(),
            deactive_positions: positions.clone(),
        };
        let _ = get_positions_status(&ps);
    });
}
