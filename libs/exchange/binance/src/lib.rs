use std::fmt;

use common::Kline;
use reqwest::Client;
use serde::{Deserialize, Serialize};
use tracing::{debug, instrument, trace, warn};

#[derive(Debug)]
pub enum BinanceError {
    Network(reqwest::Error),
    Parse(String),
    Api(String),
}
impl fmt::Display for BinanceError {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            BinanceError::Network(err) => {
                write!(f, "Network error: {}", err)
            }
            BinanceError::Parse(msg) => {
                write!(f, "Data parsing error: {}", msg)
            }
            BinanceError::Api(msg) => {
                write!(f, "Binance API error: {}", msg)
            }
        }
    }
}
impl std::error::Error for BinanceError {
    fn source(&self) -> Option<&(dyn std::error::Error + 'static)> {
        match self {
            BinanceError::Network(err) => Some(err),
            _ => None,
        }
    }
}
impl From<reqwest::Error> for BinanceError {
    fn from(err: reqwest::Error) -> Self {
        BinanceError::Network(err)
    }
}

#[derive(Debug, Clone, Copy, Serialize, Deserialize)]
pub enum KlinesInterval {
    #[serde(rename = "1s")]
    Sec1,
    #[serde(rename = "1m")]
    Min1,
    #[serde(rename = "3m")]
    Min3,
    #[serde(rename = "5m")]
    Min5,
    #[serde(rename = "15m")]
    Min15,
    #[serde(rename = "30m")]
    Min30,
    #[serde(rename = "1h")]
    Hour1,
    #[serde(rename = "2h")]
    Hour2,
    #[serde(rename = "4h")]
    Hour4,
    #[serde(rename = "6h")]
    Hour6,
    #[serde(rename = "8h")]
    Hour8,
    #[serde(rename = "12h")]
    Hour12,
    #[serde(rename = "1d")]
    Day1,
    #[serde(rename = "3d")]
    Day3,
    #[serde(rename = "1w")]
    Week1,
    #[serde(rename = "1M")]
    Month1,
}
impl fmt::Display for KlinesInterval {
    fn fmt(&self, f: &mut fmt::Formatter) -> fmt::Result {
        let s = match self {
            Self::Sec1 => "1s",
            Self::Min1 => "1m",
            Self::Min3 => "3m",
            Self::Min5 => "5m",
            Self::Min15 => "15m",
            Self::Min30 => "30m",
            Self::Hour1 => "1h",
            Self::Hour2 => "2h",
            Self::Hour4 => "4h",
            Self::Hour6 => "6h",
            Self::Hour8 => "8h",
            Self::Hour12 => "12h",
            Self::Day1 => "1d",
            Self::Day3 => "3d",
            Self::Week1 => "1w",
            Self::Month1 => "1M",
        };
        write!(f, "{}", s)
    }
}

#[instrument(level = "debug", skip(client), fields(%symbol, %timeframe, %base_url))]
pub async fn get_binance_klines_spot(
    client: &Client,
    symbol: &str,
    timeframe: KlinesInterval,
    limit: Option<u16>,
    start_time: Option<u64>,
    end_time: Option<u64>,
    base_url: &str,
) -> Result<Vec<Kline>, BinanceError> {
    let mut params = vec![
        ("symbol", symbol.to_uppercase()),
        ("interval", timeframe.to_string()),
    ];
    if let Some(limit) = limit {
        params.push(("limit", limit.to_string()));
    }
    if let Some(start) = start_time {
        params.push(("startTime", start.to_string()));
    }
    if let Some(end) = end_time {
        params.push(("endTime", end.to_string()));
    }

    debug!("Sending request to Binance API");

    let response: reqwest::Response = match client.get(base_url).query(&params).send().await {
        Ok(resp) => resp,
        Err(e) => {
            warn!(?e, "Network error while calling Binance API");
            return Err(BinanceError::Network(e));
        }
    };

    let response = match response.error_for_status() {
        Ok(resp) => resp,
        Err(e) => {
            warn!(?e, "Binance API returned error status");
            return Err(BinanceError::Network(e));
        }
    };

    let raw_data: Vec<Vec<serde_json::Value>> = response.json().await?;

    trace!(raw_count = raw_data.len(), "Raw klines data received");

    let klines: Result<Vec<Kline>, _> = raw_data.into_iter().map(Kline::try_from).collect();

    let klines = klines.map_err(|e| {
        warn!(?e, "Failed to parse kline data from Binance response");
        BinanceError::Parse(e.to_string())
    })?;

    debug!(
        klines_count = klines.len(),
        "Klines data parsed successfully"
    );
    Ok(klines)
}
