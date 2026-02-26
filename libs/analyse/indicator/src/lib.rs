pub mod indicator_error;
// pub use indicator_error::indicator_error;

#[cfg(feature = "median_price")]
pub mod median_price;

#[cfg(feature = "tr")]
pub mod true_range;

#[cfg(feature = "wf")]
pub mod williams_fractals;

#[cfg(feature = "sma")]
pub mod simple_moving_average;

#[cfg(feature = "smma")]
pub mod smoothed_moving_average;

#[cfg(feature = "ema")]
pub mod exponential_moving_average;

#[cfg(feature = "rma")]
pub mod running_moving_average;

#[cfg(feature = "wma")]
pub mod weighted_moving_average;

#[cfg(feature = "atr")]
pub mod average_true_range;

#[cfg(feature = "macd")]
pub mod moving_average_convergence_divergence;

#[cfg(feature = "supertrend")]
pub mod supertrend;
