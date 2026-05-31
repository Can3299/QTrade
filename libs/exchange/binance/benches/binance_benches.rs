#![feature(test)]

extern crate test;
use test::Bencher;

use binance::{KlinesInterval, parse_raw_klines};
use serde_json::json;

fn make_raw_kline_json(count: usize) -> Vec<Vec<serde_json::Value>> {
    (0..count)
        .map(|i| {
            let t = 1499040000000u64 + i as u64 * 60000;
            let price = 50000.0 + (i as f64).sin() * 100.0;
            vec![
                json!(t),
                json!(format!("{:.5}", price)),
                json!(format!("{:.5}", price + 10.0)),
                json!(format!("{:.5}", price - 10.0)),
                json!(format!("{:.5}", price + 2.0)),
                json!("1000.0"),
                json!(t + 59999),
                json!("50000.0"),
                json!(1000u64),
                json!("500.0"),
                json!("250.0"),
            ]
        })
        .collect()
}

#[bench]
fn bench_parse_klines_100(b: &mut Bencher) {
    let raw = make_raw_kline_json(100);
    b.iter(|| {
        let _ = parse_raw_klines(raw.clone());
    });
}

#[bench]
fn bench_parse_klines_500(b: &mut Bencher) {
    let raw = make_raw_kline_json(500);
    b.iter(|| {
        let _ = parse_raw_klines(raw.clone());
    });
}

#[bench]
fn bench_parse_klines_1000(b: &mut Bencher) {
    let raw = make_raw_kline_json(1000);
    b.iter(|| {
        let _ = parse_raw_klines(raw.clone());
    });
}

#[bench]
fn bench_klines_interval_display_all(b: &mut Bencher) {
    let intervals = [
        KlinesInterval::Sec1,
        KlinesInterval::Min1,
        KlinesInterval::Min3,
        KlinesInterval::Min5,
        KlinesInterval::Min15,
        KlinesInterval::Min30,
        KlinesInterval::Hour1,
        KlinesInterval::Hour2,
        KlinesInterval::Hour4,
        KlinesInterval::Hour6,
        KlinesInterval::Hour8,
        KlinesInterval::Hour12,
        KlinesInterval::Day1,
        KlinesInterval::Day3,
        KlinesInterval::Week1,
        KlinesInterval::Month1,
    ];
    b.iter(|| {
        for interval in &intervals {
            let _ = interval.to_string();
        }
    });
}
