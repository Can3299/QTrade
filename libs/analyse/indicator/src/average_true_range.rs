use crate::{
    exponential_moving_average::{SettingEma, calculate_ema},
    indicator_error::IndicatorError,
    running_moving_average::{SettingRma, calculate_rma},
    simple_moving_average::{SettingSma, calculate_sma},
    smoothed_moving_average::{SettingSmma, calculate_smma},
    true_range::calculate_tr,
    weighted_moving_average::{SettingWma, calculate_wma},
};

pub enum SmoothEngine {
    SMA,
    SMMA,
    EMA,
    RMA,
    WMA,
}

pub struct SettingAtr {
    pub period: usize,
    pub smooth_engine: SmoothEngine,
}

pub fn calculate_atr(
    candle_close: &[f64],
    candle_high: &[f64],
    candle_low: &[f64],
    setting: &SettingAtr,
) -> Result<Vec<f64>, IndicatorError> {
    if candle_close.is_empty() || candle_high.is_empty() || candle_low.is_empty() {
        return Err(IndicatorError::EmptyData);
    }
    if candle_close.len() != candle_high.len() || candle_high.len() != candle_low.len() {
        return Err(IndicatorError::DifferentDataLength);
    }
    if setting.period == 0 {
        return Err(IndicatorError::ImproperSetting);
    }
    if candle_close.len() <= setting.period {
        return Err(IndicatorError::ImproperDataLength);
    }

    let average_true_range: Vec<f64>;
    let true_range: Vec<f64> = match calculate_tr(&candle_close, &candle_high, &candle_low) {
        Ok(tr) => tr,
        Err(e) => return Err(e),
    };

    match setting.smooth_engine {
        SmoothEngine::SMA => {
            average_true_range = match calculate_sma(
                &true_range,
                &SettingSma {
                    period: setting.period,
                },
            ) {
                Ok(atr) => atr,
                Err(e) => return Err(e),
            }
        }
        SmoothEngine::SMMA => {
            average_true_range = match calculate_smma(
                &true_range,
                &SettingSmma {
                    period: setting.period,
                },
            ) {
                Ok(atr) => atr,
                Err(e) => return Err(e),
            }
        }
        SmoothEngine::EMA => {
            average_true_range = match calculate_ema(
                &true_range,
                &SettingEma {
                    period: setting.period,
                },
            ) {
                Ok(atr) => atr,
                Err(e) => return Err(e),
            }
        }
        SmoothEngine::RMA => {
            average_true_range = match calculate_rma(
                &true_range,
                &SettingRma {
                    period: setting.period,
                },
            ) {
                Ok(atr) => atr,
                Err(e) => return Err(e),
            }
        }
        SmoothEngine::WMA => {
            average_true_range = match calculate_wma(
                &true_range,
                &SettingWma {
                    period: setting.period,
                },
            ) {
                Ok(atr) => atr,
                Err(e) => return Err(e),
            }
        }
    }

    return Ok(average_true_range);
}
