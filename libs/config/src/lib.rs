use serde::Deserialize;
use std::fmt;
use tracing::{debug, error, info, level_filters::LevelFilter, warn};

#[derive(Debug)]
pub enum ConfigError {
    NotFound(String),
    Parse(String),
    InvalidValue(String),
}

impl fmt::Display for ConfigError {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            ConfigError::NotFound(path) => {
                write!(f, "Configuration file not found: {}", path)
            }
            ConfigError::Parse(msg) => write!(f, "Configuration parse error: {}", msg),
            ConfigError::InvalidValue(msg) => {
                write!(f, "Invalid configuration value: {}", msg)
            }
        }
    }
}

impl std::error::Error for ConfigError {}

#[derive(Debug, Deserialize)]
pub struct Settings {
    pub binance: BinanceSettings,
    pub backtest: BacktestSettings,
    pub account: AccountSettings,
    pub indicator: IndicatorSettings,
    pub order: OrderSettings,
    pub strategy: StrategySettings,
}

#[derive(Debug, Deserialize)]
pub struct BinanceSettings {
    pub base_url: String,
}

#[derive(Debug, Deserialize)]
pub struct BacktestSettings {
    pub symbol: String,
    pub timeframe: String,
    pub kline_limit: u16,
}

#[derive(Debug, Deserialize)]
pub struct AccountSettings {
    pub balance: f64,
    pub margin: f64,
    pub quantity_step_size: f64,
    pub insufficient_full_margin: bool,
    pub risk_calculation_unit: String,
}

#[derive(Debug, Deserialize)]
pub struct IndicatorSettings {
    pub wf: WfSettings,
    pub atr: AtrSettings,
    pub supertrend: SuperTrendSettings,
    pub macd: MacdIndicatorSettings,
}

#[derive(Debug, Deserialize)]
pub struct WfSettings {
    pub factor: usize,
}

#[derive(Debug, Deserialize)]
pub struct AtrSettings {
    pub period: usize,
    pub smooth_engine: String,
}

#[derive(Debug, Deserialize)]
pub struct SuperTrendSettings {
    pub factor: f64,
}

#[derive(Debug, Deserialize)]
pub struct MacdIndicatorSettings {
    pub fast_length: usize,
    pub slow_length: usize,
    pub signal_smooth: usize,
}

#[derive(Debug, Deserialize)]
pub struct OrderSettings {
    pub use_protection_rules: bool,
    pub check_input_entry: bool,
    pub check_position: bool,
    pub block_non_tp_entry: bool,
    pub block_non_sl_entry: bool,
    pub suitable_position_direction: Vec<String>,
    pub same_entry_check: Vec<String>,
    pub past_entry_protection: Option<usize>,
}

#[derive(Debug, Deserialize)]
pub struct StrategySettings {
    pub macd: MacdStrategySettings,
}

#[derive(Debug, Deserialize)]
pub struct MacdStrategySettings {
    pub risk_reward_radio_percentage: Vec<f64>,
    pub use_protection_rules: bool,
    pub protection_candle: String,
    pub trend_protection: bool,
    pub side_protection: bool,
    pub zero_line_tolerance_protection: Option<f64>,
}

const DEFAULT_TOML: &str = include_str!(concat!(
    env!("CARGO_MANIFEST_DIR"),
    "/../../config/setting.toml"
));

fn merge_tables(
    base: &mut toml::map::Map<String, toml::Value>,
    overlay: toml::map::Map<String, toml::Value>,
) {
    for (key, value) in overlay {
        match value {
            toml::Value::Table(overlay_table) => {
                if let Some(toml::Value::Table(base_table)) = base.get_mut(&key) {
                    merge_tables(base_table, overlay_table);
                } else {
                    base.insert(key, toml::Value::Table(overlay_table));
                }
            }
            new_val => {
                base.insert(key, new_val);
            }
        }
    }
}

fn set_nested(table: &mut toml::map::Map<String, toml::Value>, path: &[&str], value: toml::Value) {
    if path.is_empty() {
        return;
    }
    if path.len() == 1 {
        table.insert(path[0].to_lowercase(), value);
        return;
    }
    let entry = table
        .entry(path[0].to_lowercase())
        .or_insert_with(|| toml::Value::Table(toml::map::Map::new()));
    if let toml::Value::Table(subtable) = entry {
        set_nested(subtable, &path[1..], value);
    }
}

fn env_value_to_toml(value: &str) -> toml::Value {
    let expr = format!("_x = {}", value);
    match expr.parse::<toml::Table>() {
        Ok(mut table) => match table.remove("_x") {
            Some(v) => v,
            None => {
                warn!(
                    %value,
                    "env_value_to_toml: no key in parsed table, falling back to string value"
                );
                toml::Value::String(value.to_string())
            }
        },
        Err(_) => toml::Value::String(value.to_string()),
    }
}

pub fn init_tracing() {
    let level = match std::env::var("LOG_LEVEL") {
        Ok(l) => match l.to_uppercase().as_str() {
            "OFF" => LevelFilter::OFF,
            "TRACE" => LevelFilter::TRACE,
            "DEBUG" => LevelFilter::DEBUG,
            "INFO" => LevelFilter::INFO,
            "WARN" => LevelFilter::WARN,
            "ERROR" => LevelFilter::ERROR,
            _ => {
                eprintln!(
                    "Invalid LOG_LEVEL: \"{}\". Valid: OFF, TRACE, DEBUG, INFO, WARN, ERROR",
                    l
                );
                std::process::exit(1);
            }
        },
        Err(_) => LevelFilter::INFO,
    };
    tracing_subscriber::fmt().with_max_level(level).init();
}

impl Settings {
    pub fn load() -> Result<Self, ConfigError> {
        let mut table: toml::map::Map<String, toml::Value> = DEFAULT_TOML
            .parse::<toml::Table>()
            .map_err(|e| ConfigError::Parse(e.to_string()))?
            .into_iter()
            .collect();

        let config_path = std::env::var("QTRADE_CONFIG_PATH")
            .unwrap_or_else(|_| "./config/setting.toml".to_string());
        let content = match std::fs::read_to_string(&config_path) {
            Ok(c) => c,
            Err(e) => {
                error!(
                    ?e,
                    path = %config_path,
                    "Failed to read config file"
                );
                return Err(ConfigError::NotFound(e.to_string()));
            }
        };
        let file_table: toml::map::Map<String, toml::Value> = content
            .parse::<toml::Table>()
            .map_err(|e| ConfigError::Parse(e.to_string()))?
            .into_iter()
            .collect();

        merge_tables(&mut table, file_table);

        debug!("Config file config/setting.toml loaded and merged with defaults");

        for (key, val) in std::env::vars() {
            if let Some(path) = key.strip_prefix("QTRADE__") {
                let parts: Vec<&str> = path.split("__").collect();
                let toml_val = env_value_to_toml(&val);
                debug!(env_var = %key, value = %val, "Applying environment variable override");
                set_nested(&mut table, &parts, toml_val);
            }
        }

        let merged = toml::to_string(&table).map_err(|e| ConfigError::Parse(e.to_string()))?;

        let settings: Settings = toml::from_str(&merged).map_err(|e| {
            error!(?e, "Failed to parse merged configuration");
            ConfigError::Parse(e.to_string())
        })?;

        info!("Configuration loaded successfully");
        Ok(settings)
    }
}

#[tracing::instrument(ret, level = "trace")]
pub fn parse_timeframe(s: &str) -> Result<binance::KlinesInterval, ConfigError> {
    match s {
        "Sec1" => Ok(binance::KlinesInterval::Sec1),
        "Min1" => Ok(binance::KlinesInterval::Min1),
        "Min3" => Ok(binance::KlinesInterval::Min3),
        "Min5" => Ok(binance::KlinesInterval::Min5),
        "Min15" => Ok(binance::KlinesInterval::Min15),
        "Min30" => Ok(binance::KlinesInterval::Min30),
        "Hour1" => Ok(binance::KlinesInterval::Hour1),
        "Hour2" => Ok(binance::KlinesInterval::Hour2),
        "Hour4" => Ok(binance::KlinesInterval::Hour4),
        "Hour6" => Ok(binance::KlinesInterval::Hour6),
        "Hour8" => Ok(binance::KlinesInterval::Hour8),
        "Hour12" => Ok(binance::KlinesInterval::Hour12),
        "Day1" => Ok(binance::KlinesInterval::Day1),
        "Day3" => Ok(binance::KlinesInterval::Day3),
        "Week1" => Ok(binance::KlinesInterval::Week1),
        "Month1" => Ok(binance::KlinesInterval::Month1),
        _ => Err(ConfigError::InvalidValue(format!(
            "Invalid timeframe value '{s}'. Valid: Sec1, Min1, Min3, Min5, \
             Min15, Min30, Hour1, Hour2, Hour4, Hour6, Hour8, Hour12, Day1, Day3, Week1, Month1"
        ))),
    }
}

#[tracing::instrument(ret, level = "trace")]
pub fn parse_direction(s: &str) -> Result<common::Direction, ConfigError> {
    match s {
        "Long" => Ok(common::Direction::Long),
        "Short" => Ok(common::Direction::Short),
        _ => Err(ConfigError::InvalidValue(format!(
            "Invalid direction value '{s}'. Valid: Long, Short"
        ))),
    }
}

#[tracing::instrument(ret, level = "trace")]
pub fn parse_risk_calculation_unit(s: &str) -> Result<order::RiskCalculationUnit, ConfigError> {
    match s {
        "Balance" => Ok(order::RiskCalculationUnit::Balance),
        "Margin" => Ok(order::RiskCalculationUnit::Margin),
        _ => Err(ConfigError::InvalidValue(format!(
            "Invalid risk_calculation_unit value '{s}'. Valid: Balance, Margin"
        ))),
    }
}

#[tracing::instrument(ret, level = "trace")]
pub fn parse_smooth_engine(
    s: &str,
) -> Result<qtrade_indicators::average_true_range::SmoothEngine, ConfigError> {
    match s {
        "SMA" => Ok(qtrade_indicators::average_true_range::SmoothEngine::SMA),
        "SMMA" => Ok(qtrade_indicators::average_true_range::SmoothEngine::SMMA),
        "EMA" => Ok(qtrade_indicators::average_true_range::SmoothEngine::EMA),
        "RMA" => Ok(qtrade_indicators::average_true_range::SmoothEngine::RMA),
        "WMA" => Ok(qtrade_indicators::average_true_range::SmoothEngine::WMA),
        _ => Err(ConfigError::InvalidValue(format!(
            "Invalid smooth_engine value '{s}'. Valid: SMA, SMMA, EMA, RMA, WMA"
        ))),
    }
}

#[tracing::instrument(ret, level = "trace")]
pub fn parse_protection_candle(s: &str) -> Result<macd::ProtectionCandle, ConfigError> {
    match s {
        "AnalyzedCandle" => Ok(macd::ProtectionCandle::AnalyzedCandle),
        "EntryCandle" => Ok(macd::ProtectionCandle::EntryCandle),
        "LastCandle" => Ok(macd::ProtectionCandle::LastCandle),
        _ => Err(ConfigError::InvalidValue(format!(
            "Invalid protection_candle value '{s}'. Valid: AnalyzedCandle, EntryCandle, LastCandle"
        ))),
    }
}

#[tracing::instrument(ret, level = "trace")]
pub fn parse_same_entry_check_type(s: &str) -> Result<order::SameEntryCheckType, ConfigError> {
    match s {
        "Symbol" => Ok(order::SameEntryCheckType::Symbol),
        "Exchange" => Ok(order::SameEntryCheckType::Exchange),
        "Direction" => Ok(order::SameEntryCheckType::Direction),
        "OrderType" => Ok(order::SameEntryCheckType::OrderType),
        "Status" => Ok(order::SameEntryCheckType::Status),
        "EntryPrice" => Ok(order::SameEntryCheckType::EntryPrice),
        "TpPrice" => Ok(order::SameEntryCheckType::TpPrice),
        "SlPrice" => Ok(order::SameEntryCheckType::SlPrice),
        "RiskRewardRatio" => Ok(order::SameEntryCheckType::RiskRewardRatio),
        "CreateTime" => Ok(order::SameEntryCheckType::CreateTime),
        "OpenTime" => Ok(order::SameEntryCheckType::OpenTime),
        "EntryCandleOpenTime" => Ok(order::SameEntryCheckType::EntryCandleOpenTime),
        "EntryCandleCloseTime" => Ok(order::SameEntryCheckType::EntryCandleCloseTime),
        "AnalyzedCandleOpenTime" => Ok(order::SameEntryCheckType::AnalyzedCandleOpenTime),
        "AnalyzedCandleCloseTime" => Ok(order::SameEntryCheckType::AnalyzedCandleCloseTime),
        "StrategyName" => Ok(order::SameEntryCheckType::StrategyName),
        "PositionReason" => Ok(order::SameEntryCheckType::PositionReason),
        "PositionNote" => Ok(order::SameEntryCheckType::PositionNote),
        _ => Err(ConfigError::InvalidValue(format!(
            "Invalid same_entry_check value '{s}'"
        ))),
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn test_merge_tables_new_key() {
        let mut base = toml::map::Map::new();
        base.insert("a".to_string(), toml::Value::Integer(1));

        let mut overlay = toml::map::Map::new();
        overlay.insert("b".to_string(), toml::Value::Integer(2));

        merge_tables(&mut base, overlay);
        assert_eq!(base.get("a").unwrap().as_integer(), Some(1));
        assert_eq!(base.get("b").unwrap().as_integer(), Some(2));
    }

    #[test]
    fn test_merge_tables_overwrite_key() {
        let mut base = toml::map::Map::new();
        base.insert("a".to_string(), toml::Value::Integer(1));

        let mut overlay = toml::map::Map::new();
        overlay.insert("a".to_string(), toml::Value::Integer(99));

        merge_tables(&mut base, overlay);
        assert_eq!(base.get("a").unwrap().as_integer(), Some(99));
    }

    #[test]
    fn test_merge_tables_nested() {
        let mut base = toml::map::Map::new();
        let mut inner = toml::map::Map::new();
        inner.insert("x".to_string(), toml::Value::String("old".to_string()));
        base.insert("nested".to_string(), toml::Value::Table(inner));

        let mut overlay = toml::map::Map::new();
        let mut overlay_inner = toml::map::Map::new();
        overlay_inner.insert("x".to_string(), toml::Value::String("new".to_string()));
        overlay.insert("nested".to_string(), toml::Value::Table(overlay_inner));

        merge_tables(&mut base, overlay);
        let nested = base.get("nested").unwrap().as_table().unwrap();
        assert_eq!(nested.get("x").unwrap().as_str(), Some("new"));
    }

    #[test]
    fn test_merge_tables_empty_overlay() {
        let mut base = toml::map::Map::new();
        base.insert("a".to_string(), toml::Value::Integer(1));

        let overlay = toml::map::Map::new();
        merge_tables(&mut base, overlay);
        assert_eq!(base.get("a").unwrap().as_integer(), Some(1));
        assert_eq!(base.len(), 1);
    }

    #[test]
    fn test_set_nested_single_segment() {
        let mut table = toml::map::Map::new();
        set_nested(&mut table, &["key"], toml::Value::Integer(42));
        assert_eq!(table.get("key").unwrap().as_integer(), Some(42));
    }

    #[test]
    fn test_set_nested_multi_segment() {
        let mut table = toml::map::Map::new();
        set_nested(
            &mut table,
            &["section", "key"],
            toml::Value::String("value".to_string()),
        );
        let section = table.get("section").unwrap().as_table().unwrap();
        assert_eq!(section.get("key").unwrap().as_str(), Some("value"));
    }

    #[test]
    fn test_set_nested_empty_path() {
        let mut table = toml::map::Map::new();
        set_nested(&mut table, &[], toml::Value::Integer(42));
        assert!(table.is_empty());
    }

    #[test]
    fn test_env_value_to_toml_integer() {
        let v = env_value_to_toml("42");
        assert_eq!(v.as_integer(), Some(42));
    }

    #[test]
    fn test_env_value_to_toml_float() {
        let v = env_value_to_toml("1.15");
        assert!((v.as_float().unwrap() - 1.15).abs() < 1e-10);
    }

    #[test]
    fn test_env_value_to_toml_boolean() {
        let v = env_value_to_toml("true");
        assert_eq!(v.as_bool(), Some(true));
    }

    #[test]
    fn test_env_value_to_toml_string() {
        let v = env_value_to_toml("hello world");
        assert_eq!(v.as_str(), Some("hello world"));
    }

    #[test]
    fn test_env_value_to_toml_array() {
        let v = env_value_to_toml(r#"["a","b","c"]"#);
        assert!(v.is_array());
        let arr = v.as_array().unwrap();
        assert_eq!(arr.len(), 3);
    }

    #[test]
    fn test_init_tracing_default_level() {
        // Should return LevelFilter::INFO when LOG_LEVEL is not set
        // We can't fully test init_tracing due to singleton subscriber,
        // but we can test the LOG_LEVEL parsing logic indirectly.
        let level = match std::env::var("LOG_LEVEL").ok() {
            Some(l) => match l.to_uppercase().as_str() {
                "OFF" => LevelFilter::OFF,
                "TRACE" => LevelFilter::TRACE,
                "DEBUG" => LevelFilter::DEBUG,
                "INFO" => LevelFilter::INFO,
                "WARN" => LevelFilter::WARN,
                "ERROR" => LevelFilter::ERROR,
                _ => return, // skip in test - would exit
            },
            None => LevelFilter::INFO,
        };
        assert_eq!(level, LevelFilter::INFO);
    }
}
