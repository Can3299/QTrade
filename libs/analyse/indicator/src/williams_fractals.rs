use std::vec;

use crate::indicator_error::IndicatorError;
use tracing::instrument;

#[derive(Debug, Clone)]
pub struct WFData {
    pub fractal_high: bool,
    pub fractal_low: bool,
}

pub struct SettingWf {
    pub factor: usize,
}

#[instrument(level = "trace", skip_all, ret)]
pub fn calculate_wf(
    candle_high: &[f64],
    candle_low: &[f64],
    setting: &SettingWf,
) -> Result<Vec<WFData>, IndicatorError> {
    if candle_high.is_empty() || candle_low.is_empty() {
        return Err(IndicatorError::EmptyData);
    }
    if candle_high.len() != candle_low.len() {
        return Err(IndicatorError::DifferentDataLength);
    }
    if candle_high.len() < ((setting.factor * 2) + 1) {
        return Err(IndicatorError::ImproperDataLength);
    }

    let mut wf: Vec<WFData> = vec![
        WFData {
            fractal_high: false,
            fractal_low: false
        };
        candle_high.len()
    ];

    for i in setting.factor..(candle_high.len() - setting.factor) {
        let center_high = candle_high[i];
        let center_low = candle_low[i];

        let mut is_fractal_high = true;
        let mut is_fractal_low = true;

        for j in 1..=setting.factor {
            // High Fractal
            if center_high <= candle_high[i - j] || center_high <= candle_high[i + j] {
                is_fractal_high = false;
            }
            // Low Fractal
            if center_low >= candle_low[i - j] || center_low >= candle_low[i + j] {
                is_fractal_low = false;
            }

            if !is_fractal_high && !is_fractal_low {
                break;
            }
        }

        wf[i] = WFData {
            fractal_high: is_fractal_high,
            fractal_low: is_fractal_low,
        };
    }
    Ok(wf)
}
