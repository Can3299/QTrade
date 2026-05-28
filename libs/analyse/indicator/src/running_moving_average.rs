use crate::indicator_error::IndicatorError;
use tracing::instrument;

pub struct SettingRma {
    pub period: usize,
}

#[instrument(level = "trace", skip_all, ret)]
pub fn calculate_rma(
    candle_data: &[f64],
    setting: &SettingRma,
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

    let mut rma: Vec<f64> = Vec::with_capacity(candle_data.len());
    let alpha: f64 = 1.0 / setting.period as f64;
    let inv_alpha = 1.0 - alpha;

    // First Period
    for _ in 0..(setting.period - 1) {
        rma.push(0.0);
    }

    let mut last_rma: f64 =
        candle_data.iter().take(setting.period).sum::<f64>() / setting.period as f64;
    rma.push(last_rma);

    for &price in candle_data.iter().skip(setting.period) {
        let current_rma = alpha.mul_add(price, inv_alpha * last_rma);

        last_rma = current_rma;
        rma.push(current_rma);
    }

    Ok(rma)
}
