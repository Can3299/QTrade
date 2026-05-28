use crate::indicator_error::IndicatorError;
use tracing::instrument;

pub struct SettingSmma {
    pub period: usize,
}

#[instrument(level = "trace", skip_all, ret)]
pub fn calculate_smma(
    candle_data: &[f64],
    setting: &SettingSmma,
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

    let mut smma: Vec<f64> = Vec::with_capacity(candle_data.len());
    let mut prev_smma: f64;

    // First Period
    for _ in 0..(setting.period - 1) {
        smma.push(0.0);
    }

    // First SMMA
    prev_smma = candle_data.iter().take(setting.period).sum::<f64>() / setting.period as f64;
    smma.push(prev_smma);

    let period: f64 = setting.period as f64;
    let weight: f64 = period - 1.0;
    candle_data.iter().skip(setting.period).for_each(|&price| {
        prev_smma = (prev_smma * weight + price) / period;
        smma.push(prev_smma);
    });

    Ok(smma)
}
