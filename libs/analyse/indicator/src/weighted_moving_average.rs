use crate::indicator_error::IndicatorError;
use tracing::instrument;

pub struct SettingWma {
    pub period: usize,
}

#[instrument(level = "trace", skip_all, ret)]
pub fn calculate_wma(
    candle_data: &[f64],
    setting: &SettingWma,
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

    let mut wma: Vec<f64> = Vec::with_capacity(candle_data.len());
    let weight_sum: f64 = (setting.period as f64) * ((setting.period as f64) + 1.0) / 2.0;

    // First Period
    for _ in 0..(setting.period - 1) {
        wma.push(0.0);
    }

    for window in candle_data.windows(setting.period) {
        let weighted_sum: f64 = window
            .iter()
            .enumerate()
            .map(|(idx, price)| price * (idx + 1) as f64)
            .sum();

        wma.push(weighted_sum / weight_sum);
    }

    Ok(wma)
}
