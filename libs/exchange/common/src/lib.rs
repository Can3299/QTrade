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
    type Error = String;

    fn try_from(v: Vec<serde_json::Value>) -> Result<Self, Self::Error> {
        if v.len() < 11 {
            return Err("Incomplete data".to_string());
        }

        let parse_f64 = |val: &serde_json::Value| -> Result<f64, String> {
            val.as_str()
                .ok_or("Not a string")?
                .parse::<f64>()
                .map_err(|e| e.to_string())
        };

        Ok(Kline {
            open_time: v[0].as_u64().ok_or("Invalid open_time")?,
            open: parse_f64(&v[1])?,
            high: parse_f64(&v[2])?,
            low: parse_f64(&v[3])?,
            close: parse_f64(&v[4])?,
            volume: parse_f64(&v[5])?,
            close_time: v[6].as_u64().ok_or("Invalid close_time")?,
            quote_asset_volume: parse_f64(&v[7])?,
            number_of_trades: v[8].as_u64().ok_or("Invalid trades")?,
            taker_buy_base_asset_volume: parse_f64(&v[9])?,
            taker_buy_quote_asset_volume: parse_f64(&v[10])?,
        })
    }
}
