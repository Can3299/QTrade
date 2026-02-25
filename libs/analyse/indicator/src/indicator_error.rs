use core::fmt;
use std::error::Error;

#[derive(Debug)]
pub enum IndicatorError {
    EmptyData,
    DifferentDataLength,
    ImproperDataLength,
    ImproperSetting,
}
impl fmt::Display for IndicatorError {
    fn fmt(&self, f: &mut fmt::Formatter) -> fmt::Result {
        let s = match self {
            IndicatorError::EmptyData => "Input data can not be empty",
            IndicatorError::DifferentDataLength => {
                "Input data can not have a different length than input"
            }
            IndicatorError::ImproperDataLength => "Improper data length",
            IndicatorError::ImproperSetting => "Improper setting",
        };

        return write!(f, "{}", s);
    }
}
impl Error for IndicatorError {}
