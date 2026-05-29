use crate::indicator_error::IndicatorError;
use tracing::instrument;

pub struct SettingEma {
    pub period: usize,
}

#[instrument(level = "trace", skip_all, ret)]
pub fn calculate_ema(
    candle_data: &[f64],
    setting: &SettingEma,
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

    let mut ema: Vec<f64> = Vec::with_capacity(candle_data.len());
    let period_f = setting.period as f64;
    let alpha: f64 = 2.0 / (period_f + 1.0);
    let inv_alpha = 1.0 - alpha;

    // First Period
    for _ in 0..(setting.period - 1) {
        ema.push(0.0);
    }

    // First EMA
    let mut last_ema: f64 =
        candle_data.iter().take(setting.period).sum::<f64>() / setting.period as f64;
    ema.push(last_ema);

    for &price in candle_data.iter().skip(setting.period) {
        let current_ema = alpha.mul_add(price, inv_alpha * last_ema);

        last_ema = current_ema;
        ema.push(current_ema);
    }

    Ok(ema)
}
