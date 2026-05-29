use std::error::Error;
use std::fmt;

use serde::{Deserialize, Serialize};

#[derive(Debug, Clone, Copy, Default, PartialEq)]
pub enum Exchange {
    #[default]
    PaperTrading,
    Binance,
}
impl fmt::Display for Exchange {
    fn fmt(&self, f: &mut fmt::Formatter) -> fmt::Result {
        let s = match self {
            Exchange::PaperTrading => "PaperTrading",
            Exchange::Binance => "Binance",
        };

        write!(f, "{}", s)
    }
}

#[derive(Debug, Clone, Copy, Default, PartialEq)]
pub enum OrderType {
    #[default]
    Market,
    Limit,
    StopMarket,
    StopLimit,
    TrailingStop,
    Oco,
    AlgoOrder,
}
impl fmt::Display for OrderType {
    fn fmt(&self, f: &mut fmt::Formatter) -> fmt::Result {
        let s = match self {
            OrderType::Market => "Market",
            OrderType::Limit => "Limit",
            OrderType::StopMarket => "Stop Market",
            OrderType::StopLimit => "Stop Limit",
            OrderType::TrailingStop => "Trailing Stop",
            OrderType::Oco => "OCO",
            OrderType::AlgoOrder => "Algo Order",
        };

        write!(f, "{}", s)
    }
}

#[derive(Debug, Clone, Copy, Default, PartialEq)]
pub enum PositionResult {
    #[default]
    Pending,
    Open,
    Tp,
    Sl,
    Close,
    Fail,
    OpenFail,
    CloseFail,
}
impl fmt::Display for PositionResult {
    fn fmt(&self, f: &mut fmt::Formatter) -> fmt::Result {
        let s = match self {
            PositionResult::Pending => "Pending",
            PositionResult::Open => "Open",
            PositionResult::Tp => "Take Profit",
            PositionResult::Sl => "Stop Loss",
            PositionResult::Close => "Close",
            PositionResult::Fail => "Fail",
            PositionResult::OpenFail => "Open Fail",
            PositionResult::CloseFail => "Exit Fail",
        };

        write!(f, "{}", s)
    }
}

#[derive(Debug, Clone, Copy, Default, PartialEq)]
pub enum Direction {
    #[default]
    Long,
    Short,
}
impl fmt::Display for Direction {
    fn fmt(&self, f: &mut fmt::Formatter) -> fmt::Result {
        let s = match self {
            Direction::Long => "Long",
            Direction::Short => "Short",
        };

        write!(f, "{}", s)
    }
}

#[derive(Debug)]
pub enum KlineError {
    IncompleteData,
    ParseField(&'static str),
    InvalidValue(&'static str, String),
}
impl fmt::Display for KlineError {
    fn fmt(&self, f: &mut fmt::Formatter) -> fmt::Result {
        match self {
            KlineError::IncompleteData => write!(f, "Incomplete kline data"),
            KlineError::ParseField(field) => write!(f, "{}", field),
            KlineError::InvalidValue(field, msg) => write!(f, "{}: {}", field, msg),
        }
    }
}
impl Error for KlineError {}

#[derive(Debug, Clone, Copy, Serialize, Deserialize, PartialEq)]
#[serde(try_from = "Vec<serde_json::Value>")]
pub struct Kline {
    pub open_time: u64,
    pub open: f64,
    pub high: f64,
    pub low: f64,
    pub close: f64,
    pub volume: f64,
    pub close_time: u64,
    pub quote_asset_volume: f64,
    pub number_of_trades: u64,
    pub taker_buy_base_asset_volume: f64,
    pub taker_buy_quote_asset_volume: f64,
}
impl TryFrom<Vec<serde_json::Value>> for Kline {
    type Error = KlineError;

    fn try_from(v: Vec<serde_json::Value>) -> Result<Self, Self::Error> {
        if v.len() < 11 {
            return Err(KlineError::IncompleteData);
        }

        let parse_f64 = |val: &serde_json::Value, field: &'static str| -> Result<f64, KlineError> {
            val.as_str()
                .ok_or(KlineError::ParseField(field))?
                .parse::<f64>()
                .map_err(|e| KlineError::InvalidValue(field, e.to_string()))
        };

        Ok(Kline {
            open_time: v[0]
                .as_u64()
                .ok_or(KlineError::ParseField("Invalid open_time"))?,
            open: parse_f64(&v[1], "Invalid open")?,
            high: parse_f64(&v[2], "Invalid high")?,
            low: parse_f64(&v[3], "Invalid low")?,
            close: parse_f64(&v[4], "Invalid close")?,
            volume: parse_f64(&v[5], "Invalid volume")?,
            close_time: v[6]
                .as_u64()
                .ok_or(KlineError::ParseField("Invalid close_time"))?,
            quote_asset_volume: parse_f64(&v[7], "Invalid quote_asset_volume")?,
            number_of_trades: v[8]
                .as_u64()
                .ok_or(KlineError::ParseField("Invalid trades"))?,
            taker_buy_base_asset_volume: parse_f64(&v[9], "Invalid taker_buy_base_asset_volume")?,
            taker_buy_quote_asset_volume: parse_f64(
                &v[10],
                "Invalid taker_buy_quote_asset_volume",
            )?,
        })
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use serde_json::json;

    #[test]
    fn test_kline_try_from_valid() {
        let data = vec![
            json!(1000000),
            json!("50000.5"),
            json!("50100.0"),
            json!("49900.0"),
            json!("50050.0"),
            json!("100.5"),
            json!(2000000),
            json!("5000000"),
            json!(1500),
            json!("60.5"),
            json!("3000000"),
        ];
        let kline = Kline::try_from(data).unwrap();
        assert_eq!(kline.open_time, 1000000);
        assert!((kline.open - 50000.5).abs() < 1e-9);
        assert!((kline.high - 50100.0).abs() < 1e-9);
        assert!((kline.low - 49900.0).abs() < 1e-9);
        assert!((kline.close - 50050.0).abs() < 1e-9);
        assert!((kline.volume - 100.5).abs() < 1e-9);
        assert_eq!(kline.close_time, 2000000);
        assert!((kline.quote_asset_volume - 5000000.0).abs() < 1e-9);
        assert_eq!(kline.number_of_trades, 1500);
        assert!((kline.taker_buy_base_asset_volume - 60.5).abs() < 1e-9);
        assert!((kline.taker_buy_quote_asset_volume - 3000000.0).abs() < 1e-9);
    }

    #[test]
    fn test_kline_try_from_incomplete() {
        let data = vec![json!("1"), json!("2"), json!("3")];
        let err = Kline::try_from(data).unwrap_err();
        assert!(matches!(err, KlineError::IncompleteData));
    }

    #[test]
    fn test_kline_try_from_invalid_open_time() {
        let data = vec![
            json!("not_a_number"),
            json!("50000.5"),
            json!("50100.0"),
            json!("49900.0"),
            json!("50050.0"),
            json!("100.5"),
            json!("2000000"),
            json!("5000000"),
            json!("1500"),
            json!("60.5"),
            json!("3000000"),
        ];
        let err = Kline::try_from(data).unwrap_err();
        assert!(matches!(err, KlineError::ParseField(_)));
    }

    #[test]
    fn test_kline_try_from_invalid_close() {
        let data = vec![
            json!("1000000"),
            json!("50000.5"),
            json!("50100.0"),
            json!("49900.0"),
            json!("not_a_float"),
            json!("100.5"),
            json!("2000000"),
            json!("5000000"),
            json!("1500"),
            json!("60.5"),
            json!("3000000"),
        ];
        let err = Kline::try_from(data).unwrap_err();
        assert!(matches!(
            err,
            KlineError::ParseField(_) | KlineError::InvalidValue(_, _)
        ));
    }

    #[test]
    fn test_kline_try_from_open_time_not_u64() {
        let data = vec![
            json!(false),
            json!("50000.5"),
            json!("50100.0"),
            json!("49900.0"),
            json!("50050.0"),
            json!("100.5"),
            json!("2000000"),
            json!("5000000"),
            json!("1500"),
            json!("60.5"),
            json!("3000000"),
        ];
        let err = Kline::try_from(data).unwrap_err();
        assert!(matches!(err, KlineError::ParseField(_)));
    }

    #[test]
    fn test_exchange_display() {
        assert_eq!(Exchange::PaperTrading.to_string(), "PaperTrading");
        assert_eq!(Exchange::Binance.to_string(), "Binance");
    }

    #[test]
    fn test_order_type_display() {
        assert_eq!(OrderType::Market.to_string(), "Market");
        assert_eq!(OrderType::Limit.to_string(), "Limit");
        assert_eq!(OrderType::StopMarket.to_string(), "Stop Market");
        assert_eq!(OrderType::StopLimit.to_string(), "Stop Limit");
        assert_eq!(OrderType::TrailingStop.to_string(), "Trailing Stop");
        assert_eq!(OrderType::Oco.to_string(), "OCO");
        assert_eq!(OrderType::AlgoOrder.to_string(), "Algo Order");
    }

    #[test]
    fn test_direction_display() {
        assert_eq!(Direction::Long.to_string(), "Long");
        assert_eq!(Direction::Short.to_string(), "Short");
    }

    #[test]
    fn test_position_result_display() {
        assert_eq!(PositionResult::Pending.to_string(), "Pending");
        assert_eq!(PositionResult::Tp.to_string(), "Take Profit");
        assert_eq!(PositionResult::Sl.to_string(), "Stop Loss");
        assert_eq!(PositionResult::CloseFail.to_string(), "Exit Fail");
    }

    #[test]
    fn test_exchange_default() {
        assert_eq!(Exchange::default(), Exchange::PaperTrading);
    }

    #[test]
    fn test_kline_error_display() {
        let err = KlineError::IncompleteData;
        assert_eq!(err.to_string(), "Incomplete kline data");
    }

    #[test]
    fn test_kline_error_error_trait() {
        fn assert_error<T: Error>() {}
        assert_error::<KlineError>();
    }
}
