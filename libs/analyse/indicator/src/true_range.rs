use crate::indicator_error::IndicatorError;
use tracing::instrument;

#[instrument(level = "trace", skip_all, ret)]
pub fn calculate_tr(
    candle_close: &[f64],
    candle_high: &[f64],
    candle_low: &[f64],
) -> Result<Vec<f64>, IndicatorError> {
    if candle_close.is_empty() || candle_high.is_empty() || candle_low.is_empty() {
        return Err(IndicatorError::EmptyData);
    }
    if candle_close.len() != candle_high.len() || candle_high.len() != candle_low.len() {
        return Err(IndicatorError::DifferentDataLength);
    }

    let mut tr: Vec<f64> = Vec::with_capacity(candle_close.len());

    // First candle
    tr.push(candle_high[0] - candle_low[0]);

    tr.extend(
        candle_high
            .iter()
            .skip(1)
            .zip(candle_low.iter().skip(1))
            .zip(candle_close.iter())
            .map(|((&high, &low), &prev_close)| {
                let h_l: f64 = high - low;
                let h_pc: f64 = (high - prev_close).abs();
                let l_pc: f64 = (low - prev_close).abs();

                h_l.max(h_pc).max(l_pc)
            }),
    );

    Ok(tr)
}
