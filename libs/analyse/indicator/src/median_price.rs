use crate::indicator_error::IndicatorError;
use tracing::instrument;

#[instrument(level = "trace", skip_all, ret)]
pub fn calculate_median_price(
    candle_high: &[f64],
    candle_low: &[f64],
) -> Result<Vec<f64>, IndicatorError> {
    if candle_high.is_empty() || candle_low.is_empty() {
        return Err(IndicatorError::EmptyData);
    }
    if candle_high.len() != candle_low.len() {
        return Err(IndicatorError::DifferentDataLength);
    }

    let median_price: Vec<f64> = candle_high
        .iter()
        .zip(candle_low.iter())
        .map(|(&high, &low)| (high + low) / 2.0)
        .collect();

    Ok(median_price)
}
