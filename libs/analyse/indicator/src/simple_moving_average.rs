use crate::indicator_error::IndicatorError;
use tracing::instrument;

pub struct SettingSma {
    pub period: usize,
}

#[instrument(level = "trace", skip_all, ret)]
pub fn calculate_sma(
    candle_data: &[f64],
    setting: &SettingSma,
) -> Result<Vec<f64>, IndicatorError> {
    if candle_data.is_empty() {
        return Err(IndicatorError::EmptyData);
    }
    if setting.period == 0 {
        return Err(IndicatorError::ImproperSetting);
    }
    if candle_data.len() <= setting.period {
        return Err(IndicatorError::ImproperDataLength);
    }

    let mut sma: Vec<f64> = Vec::with_capacity(candle_data.len());
    let mut current_window_sum: f64 = candle_data[..setting.period].iter().sum();

    // First Period
    for _ in 0..(setting.period - 1) {
        sma.push(0.0);
    }

    // First SMA
    sma.push(current_window_sum / setting.period as f64);

    for i in setting.period..candle_data.len() {
        current_window_sum += candle_data[i] - candle_data[i - setting.period];
        sma.push(current_window_sum / setting.period as f64);
    }

    Ok(sma)
}
