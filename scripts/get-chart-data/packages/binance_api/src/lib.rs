use std::fmt;

use reqwest::{Client, Response};
use tracing::{trace, debug ,info, warn, error};
use time;


#[derive(serde::Serialize)]
pub enum KlinesIntervalEnum {
    Sec1,
    Min1,
    Min3,
    Min5,
    Min15,
    Min30,
    Hour1,
    Hour2,
    Hour4,
    Hour6,
    Hour8,
    Hour12,
    Day1,
    Day3,
    Week1,
    Month1,
}
impl fmt::Display for KlinesIntervalEnum {
    fn fmt(&self, f: &mut fmt::Formatter) -> fmt::Result {
        let s = match self {
            KlinesIntervalEnum::Sec1 => "1s",
            KlinesIntervalEnum::Min1 => "1m",
            KlinesIntervalEnum::Min3 => "3m",
            KlinesIntervalEnum::Min5 => "5m",
            KlinesIntervalEnum::Min15 => "15m",
            KlinesIntervalEnum::Min30 => "30m",
            KlinesIntervalEnum::Hour1 => "1h",
            KlinesIntervalEnum::Hour2 => "2h",
            KlinesIntervalEnum::Hour4 => "4h",
            KlinesIntervalEnum::Hour6 => "6h",
            KlinesIntervalEnum::Hour8 => "8h",
            KlinesIntervalEnum::Hour12 => "12h",
            KlinesIntervalEnum::Day1 => "1d",
            KlinesIntervalEnum::Day3 => "3d",
            KlinesIntervalEnum::Week1 => "1w",
            KlinesIntervalEnum::Month1 => "1M",
        };

        write!(f, "{}", s)
    }
}

#[derive(PartialEq)]
pub enum DataType {
    Simple,
    Detailed,
}
#[derive(PartialEq)]
pub enum DataFormat {
        Normal,
        Extended,
}
pub struct DataStruct {
    pub data_type: DataType,
    pub data_format: DataFormat,
}

#[derive(serde::Serialize)]
pub struct NormalCandle {
    pub open_time: String,
    pub open: f64,
    pub high: f64,
    pub low: f64,
    pub close: f64,
    pub volume: f64,
    pub close_time: String,
    pub quote_asset_volume: f64,
    pub number_of_trades: u64,
    pub taker_buy_base_asset_volume: f64,
    pub taker_buy_quote_asset_volume: f64,
}
#[derive(serde::Serialize)]
pub struct ExtendedCandle {
    pub open_time: String,
    pub open: f64,
    pub high: f64,
    pub low: f64,
    pub close: f64,
    pub volume: f64,
    pub close_time: String,
    pub quote_asset_volume: f64,
    pub number_of_trades: u64,
    pub taker_buy_base_asset_volume: f64,
    pub taker_buy_quote_asset_volume: f64,
    pub true_range: f64,
    pub average_true_range: f64,
    pub relative_strength_index: f64,
    pub killzone: String, // Enum
}
#[derive(serde::Serialize)]
#[serde(untagged)]
pub enum CandleStruct {
    Normal(NormalCandle),
    Extended(ExtendedCandle),
}
#[derive(serde::Serialize)]
pub struct SimpleData {
    pub symbol: String,
    pub timeframe: KlinesIntervalEnum,
    pub start_time: String,
    pub end_time: String,

    pub candles: Vec<CandleStruct>,
}
#[derive(serde::Serialize)]
pub struct DetailedData {
    pub symbol: String,
    pub timeframe: KlinesIntervalEnum,
    pub start_time: String,
    pub end_time: String,

    pub candles: Vec<CandleStruct>,
}
pub enum ReturnDataType {
    Simple(SimpleData),
    Detailed(DetailedData),
}


pub async fn get_binance_klines_spot(symbol: String, timeframe: KlinesIntervalEnum, data_amount: Option<i32>, data_start_time: Option<i64>, data_end_time: Option<i64>, data_structure: DataStruct) -> Result<ReturnDataType, Option<reqwest::Error>> {
    let url: &str = "https://api.binance.com/api/v3/klines";

    let client: Client = Client::new();


    // Paramaters
    let mut params: Vec<(&str, String)> = vec![
        ("symbol", symbol.to_uppercase()),
        ("interval", timeframe.to_string()),
    ];
    if let Some(limit) = data_amount {
        params.push(("limit", limit.to_string()));
    }
    if let Some(start) = data_start_time {
        params.push(("startTime", start.to_string()));
    }
    if let Some(end) = data_end_time {
        params.push(("endTime", end.to_string()));
    }


    // Make Request
    let response: serde_json::Value = client
        .get(url)
        .query(&params)
        .send()
        .await?
        .json::<serde_json::Value>()
        .await?;

    let data_start: u64 = match response.get(0).and_then(|obj| obj.get(0)).and_then(|timestamp| timestamp.as_u64()) {
        Some(v) => v,
        None => {
            error!("Failed to get first timestamp from the response");
            return Err(None);
        }
    };
    let data_end: u64 = match response.as_array().and_then(|array| array.last()).and_then(|obj| obj.get(6)).and_then(|timestamp| timestamp.as_u64()) {
        Some(v) => v,
        None => {
            error!("Failed to get last timestamp from the response");
            return Err(None);
        }
    };


    if data_structure.data_type == DataType::Simple {
        let mut candle_data: Vec<CandleStruct> = vec![];
        if data_structure.data_format == DataFormat::Normal {
            for candle in response.as_array().unwrap() {
                let candle = NormalCandle {
                    open_time: time::timestamp_ms_to_string(candle[0].as_u64().unwrap()),
                    open: candle[1].as_str().and_then(|s| s.parse::<f64>().ok()).unwrap(),
                    high: candle[2].as_str().and_then(|s| s.parse::<f64>().ok()).unwrap(),
                    low: candle[3].as_str().and_then(|s| s.parse::<f64>().ok()).unwrap(),
                    close: candle[4].as_str().and_then(|s| s.parse::<f64>().ok()).unwrap(),
                    volume: candle[5].as_str().and_then(|s| s.parse::<f64>().ok()).unwrap(),
                    close_time: time::timestamp_ms_to_string(candle[6].as_u64().unwrap()),
                    quote_asset_volume: candle[7].as_str().and_then(|s| s.parse::<f64>().ok()).unwrap(),
                    number_of_trades: candle[8].as_u64().unwrap(),
                    taker_buy_base_asset_volume: candle[9].as_str().and_then(|s| s.parse::<f64>().ok()).unwrap(),
                    taker_buy_quote_asset_volume: candle[10].as_str().and_then(|s| s.parse::<f64>().ok()).unwrap(),
                };

                candle_data.push(CandleStruct::Normal(candle));
            }

        } else if data_structure.data_format == DataFormat::Extended {

        }


        let data: SimpleData = SimpleData {
            symbol: symbol,
            timeframe: timeframe,
            start_time: time::timestamp_ms_to_string(data_start),
            end_time: time::timestamp_ms_to_string(data_end),

            candles: candle_data,
        };
        return Ok(ReturnDataType::Simple(data));
    } else if data_structure.data_type == DataType::Detailed {

    }


    return Err(None);
}