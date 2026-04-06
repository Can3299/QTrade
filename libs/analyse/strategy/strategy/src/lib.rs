use std::fmt;

pub enum Strategy {
    Macd, // macd
}
impl fmt::Display for Strategy {
    fn fmt(&self, f: &mut fmt::Formatter) -> fmt::Result {
        let s = match self {
            Strategy::Macd => "MACD",
        };

        return write!(f, "{}", s);
    }
}
