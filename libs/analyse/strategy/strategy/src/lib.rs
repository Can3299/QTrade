use std::fmt;

pub enum Strategy {
    Macd, // macd
}
impl fmt::Display for Strategy {
    fn fmt(&self, f: &mut fmt::Formatter) -> fmt::Result {
        let s = match self {
            Strategy::Macd => "MACD",
        };

        write!(f, "{}", s)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn test_strategy_display_macd() {
        assert_eq!(Strategy::Macd.to_string(), "MACD");
    }
}
