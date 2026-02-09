pub struct DateTimeParts {
    pub year: u32,
    pub month: u32,
    pub day: u32,
    pub hour: u32,
    pub minute: u32,
    pub second: u32,
    pub millis: u32,
}


fn is_leap(year: u32) -> bool {
    (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0)
}
pub fn ms_to_datetime_parts(ms: u64) -> DateTimeParts {
    let mut secs = ms / 1000;
    let millis = (ms % 1000) as u32;

    let mut days = (secs / 86_400) as u64;
    secs %= 86_400;

    let hour = (secs / 3600) as u32;
    let minute = ((secs % 3600) / 60) as u32;
    let second = (secs % 60) as u32;

    let mut year: u32 = 1970;
    loop {
        let days_in_year = if is_leap(year) { 366 } else { 365 };
        if days >= days_in_year {
            days -= days_in_year;
            year += 1;
        } else {
            break;
        }
    }

    let mut month: u32 = 0;
    let mut day_in_month = days;
    let month_days = [31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31];

    for (i, &d) in month_days.iter().enumerate() {
        let dim = if i == 1 && is_leap(year) { d + 1 } else { d };
        if day_in_month >= dim {
            day_in_month -= dim;
            month += 1;
        } else {
            break;
        }
    }

    DateTimeParts {
        year,
        month: month + 1,
        day: (day_in_month + 1) as u32,
        hour,
        minute,
        second,
        millis,
    }
}

pub fn timestamp_ms_to_string(ms: u64) -> String {
    let parts = ms_to_datetime_parts(ms);
    
    format!(
        "{:04}-{:02}-{:02} {:02}:{:02}:{:02}.{:03}",
        parts.year,
        parts.month,
        parts.day,
        parts.hour,
        parts.minute,
        parts.second,
        parts.millis
    )
}


#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn check_conversion() {
        let timestamp_one: u64 = 0000000000000;
        let result_one: String = timestamp_ms_to_string(timestamp_one);
        assert_eq!(result_one, "1970-01-01 00:00:00.000");
        
        let timestamp_two: u64 = 946684800000;
        let result_two: String = timestamp_ms_to_string(timestamp_two);
        assert_eq!(result_two, "2000-01-01 00:00:00.000");
    }
}
