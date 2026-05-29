use serde::Deserialize;
use std::fmt;
use tracing::{debug, error, info, level_filters::LevelFilter, warn};

#[derive(Debug)]
pub enum ConfigError {
    NotFound(String),
    Parse(String),
}

impl fmt::Display for ConfigError {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            ConfigError::NotFound(path) => {
                write!(f, "Configuration file not found: {}", path)
            }
            ConfigError::Parse(msg) => write!(f, "Configuration parse error: {}", msg),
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
