use crate::exponential_moving_average::{SettingEma, calculate_ema};
use crate::indicator_error::IndicatorError;

pub struct MacdData {
    pub macd_line: f64,
    pub signal_line: f64,
    pub histogram: f64,
}

pub struct SettingMacd {
    pub fast_length: usize,
    pub slow_length: usize,
    pub signal_smooth: usize,
}

pub fn calculate_macd(
    candle_data: &[f64],
    setting: &SettingMacd,
) -> Result<Vec<MacdData>, IndicatorError> {
    if candle_data.is_empty() {
        return Err(IndicatorError::EmptyData);
    }
    if setting.fast_length == 0 {
        return Err(IndicatorError::ImproperSetting);
    }
    if setting.slow_length == 0 {
        return Err(IndicatorError::ImproperSetting);
    }
    if setting.signal_smooth == 0 {
        return Err(IndicatorError::ImproperSetting);
    }

    let macd_line: Vec<f64>;
    let signal_line: Vec<f64>;

    let ema_fast: Vec<f64> = match calculate_ema(
        candle_data,
        &SettingEma {
            period: setting.fast_length,
        },
    ) {
        Ok(ema) => ema,
        Err(e) => return Err(e),
    };
    let ema_slow: Vec<f64> = match calculate_ema(
        candle_data,
        &SettingEma {
            period: setting.slow_length,
        },
    ) {
        Ok(ema) => ema,
        Err(e) => return Err(e),
    };

    // MACD Line
    macd_line = ema_fast
        .iter()
        .zip(&ema_slow)
        .map(|(fast, slow)| fast - slow)
        .collect();

    // Signal Line
    signal_line = match calculate_ema(
        &macd_line,
        &SettingEma {
            period: setting.signal_smooth,
        },
    ) {
        Ok(ema) => ema,
        Err(e) => return Err(e),
    };

    // Histogram and All
    let macd: Vec<MacdData> = macd_line
        .into_iter()
        .zip(signal_line)
        .map(|(macd_line, signal_line)| MacdData {
            macd_line: macd_line,
            signal_line: signal_line,
            histogram: macd_line - signal_line,
        })
        .collect();

    return Ok(macd);
}
