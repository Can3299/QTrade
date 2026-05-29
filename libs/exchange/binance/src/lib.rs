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

#[derive(Debug, Clone, Copy, PartialEq, Serialize, Deserialize)]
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

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn test_klines_interval_display() {
        assert_eq!(KlinesInterval::Sec1.to_string(), "1s");
        assert_eq!(KlinesInterval::Min1.to_string(), "1m");
        assert_eq!(KlinesInterval::Min3.to_string(), "3m");
        assert_eq!(KlinesInterval::Min5.to_string(), "5m");
        assert_eq!(KlinesInterval::Min15.to_string(), "15m");
        assert_eq!(KlinesInterval::Min30.to_string(), "30m");
        assert_eq!(KlinesInterval::Hour1.to_string(), "1h");
        assert_eq!(KlinesInterval::Hour2.to_string(), "2h");
        assert_eq!(KlinesInterval::Hour4.to_string(), "4h");
        assert_eq!(KlinesInterval::Hour6.to_string(), "6h");
        assert_eq!(KlinesInterval::Hour8.to_string(), "8h");
        assert_eq!(KlinesInterval::Hour12.to_string(), "12h");
        assert_eq!(KlinesInterval::Day1.to_string(), "1d");
        assert_eq!(KlinesInterval::Day3.to_string(), "3d");
        assert_eq!(KlinesInterval::Week1.to_string(), "1w");
        assert_eq!(KlinesInterval::Month1.to_string(), "1M");
    }

    #[test]
    fn test_klines_interval_serde_roundtrip() {
        let variants = [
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
        for variant in variants {
            let serialized = serde_json::to_string(&variant).unwrap();
            let deserialized: KlinesInterval = serde_json::from_str(&serialized).unwrap();
            assert_eq!(variant, deserialized);
        }
    }

    #[test]
    fn test_binance_error_display() {
        let err = BinanceError::Parse("test error".to_string());
        assert_eq!(err.to_string(), "Data parsing error: test error");

        let err = BinanceError::Api("bad symbol".to_string());
        assert_eq!(err.to_string(), "Binance API error: bad symbol");
    }
}
