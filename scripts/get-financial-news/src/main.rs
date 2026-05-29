use core::fmt;
use std::env;
use std::error::Error;

use chrono::{Datelike, Local};
use rand::{RngExt, rngs::ThreadRng};
use reqwest::{
    Client,
    header::{COOKIE, USER_AGENT},
};
use scraper::{Html, Selector};
use tracing::{debug, error, info, level_filters::LevelFilter, trace, warn};

#[derive(Debug)]
struct ScriptError(String);

impl fmt::Display for ScriptError {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        write!(f, "{}", self.0)
    }
}

impl std::error::Error for ScriptError {}

const APP_NAME: &str = env!("CARGO_PKG_NAME");
const APP_DESCRIPTION: &str = env!("CARGO_PKG_DESCRIPTION");
const APP_AUTHORS: &str = env!("CARGO_PKG_AUTHORS");
const APP_VERSION: &str = env!("CARGO_PKG_VERSION");

#[derive(Debug, serde::Serialize)]
enum NewsImpact {
    NonEconomic,
    LowImpact,
    MediumImpact,
    HighImpact,
}
impl fmt::Display for NewsImpact {
    fn fmt(&self, f: &mut std::fmt::Formatter) -> std::fmt::Result {
        let s = match self {
            NewsImpact::NonEconomic => "Non-Economic",
            NewsImpact::LowImpact => "Low-Impact",
            NewsImpact::MediumImpact => "Medium-Impact",
            NewsImpact::HighImpact => "High-Impact",
        };

        write!(f, "{}", s)
    }
}

#[derive(Debug, serde::Serialize)]
struct CalendarEvent {
    time: String,
    currency: String,
    impact: NewsImpact,
    event_title: String,
    actual: String,
    forecast: String,
    previous: String,
}

fn get_random_user_agent(rng: &mut ThreadRng) -> &str {
    let user_agents: [&str; 9] = [
        "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/136.0.7103.48 Safari/537.36", // Chrome-Windows
        "Mozilla/5.0 (Windows NT 10.0; Win64; x64; rv:145.0) Gecko/20100101 Firefox/145.0", // Firefox-Windows
        "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/137.0.0.0 Safari/537.36 Edg/137.0.0.0", // Edge-Windows
        "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/138.0.0.0 Safari/537.36", // Chrome-Linux
        "Mozilla/5.0 (Windows NT 10.0; Win64; x64; rv:145.0) Gecko/20100101 Firefox/145.0", // Firefox-Linux
        "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/142.0.0.0 Safari/537.36 Edg/142.0.0.0", // Edge-Linux
        "Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/136.0.0.0 Safari/537.36", // Chrome-MacOS
        "Mozilla/5.0 (Macintosh; Intel Mac OS X 10.15; rv:145.0) Gecko/20100101 Firefox/145.0", // Firefox-MacOS
        "Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/18.3.1 Safari/605.1.15", // Saferi-MacOS
    ];

    user_agents[rng.random_range(0..user_agents.len())]
}

#[tokio::main]
async fn main() -> Result<(), Box<dyn Error>> {
    let log_level: LevelFilter;
    if let Ok(level) = env::var("LOG_LEVEL") {
        match level.to_uppercase().as_str() {
            "OFF" => log_level = LevelFilter::OFF,
            "TRACE" => log_level = LevelFilter::TRACE,
            "DEBUG" => log_level = LevelFilter::DEBUG,
            "INFO" => log_level = LevelFilter::INFO,
            "WARN" => log_level = LevelFilter::WARN,
            "ERROR" => log_level = LevelFilter::ERROR,
            _ => {
                return Err(Box::new(ScriptError(format!(
                    "Log level \"{}\" is not suitable. Valid: OFF, TRACE, DEBUG, INFO, WARN, ERROR",
                    level
                ))) as Box<dyn Error>);
            }
        }
    } else {
        log_level = LevelFilter::INFO;
    }
    tracing_subscriber::fmt().with_max_level(log_level).init();

    // Parameters
    enum NearDay {
        Yesterday,
        Today,
        Tomorrow,
    }
    enum TimePeriod {
        Day,
        Week,
        Month,
        Year,
    }
    enum NewsDate {
        Simple(NearDay),
        Period(u8),
        PeriodType(TimePeriod),
        Specific(NewsType),
    }
    enum NewsType {
        Past,
        Future,
        All,
    }
    enum ReturnFormat {
        Normal,
        CSV,
        JsNormal,
        JsPretty,
    }
    let news_date: NewsDate;
    let mut news_type: NewsType = NewsType::All;
    let mut min_news_impact: NewsImpact = NewsImpact::NonEconomic;
    let mut return_format: ReturnFormat = ReturnFormat::Normal;
    let financial_news_base_url: String =
        String::from("https://www.forexfactory.com/calendar?day=");

    // Get Parameters
    {
        let help_page: String = format!(
            "{} - {}\n{}\n{}",
            APP_NAME,
            APP_VERSION,
            APP_DESCRIPTION,
            r##"// -ND / --news-date  <enum(Yesterday/Today/Tomorrow)> / <integer-u8> <enum(Day/Week/Month/Year)> <enum(Past/Future)>
// -NT / --news-type  <enum(Past/Future/All)>
// --min-news-impact  <enum(NonEconomic/LowImpact/MediumImpact/HighImpact)>
// --output-format  <enum(Normal/CSV/JsNormal/JsPretty)>
// -h / --help  ?<arg>                                                                    // Provides information about the operation of the program"##
        );
        let args: Vec<String> = env::args().collect();
        let mut operation_succesful: bool = true;

        let mut temp_news_date: Option<NewsDate> = None;

        let mut i: usize = 1; // Pass App Name
        while i < args.len() {
            let arg: &String = &args[i];
            let next_arg: Option<&String> = args.get(i + 1);

            match arg.as_str() {
                "-ND" | "--news-date" => {
                    if let Some(next_arg) = next_arg {
                        if next_arg.starts_with("-") {
                            error!(param = "News Date", "Failed to get parameter value");
                            operation_succesful = false;
                        } else {
                            if let Ok(num) = next_arg.parse::<u8>() {
                                let time_arg: &String = &args[i + 2];
                                temp_news_date = Some(NewsDate::Period(num));

                                if args[i + 2].starts_with("-") {
                                    error!(
                                        param = "News Date Enum",
                                        "Failed to get parameter value"
                                    );
                                    operation_succesful = false;
                                } else {
                                    match time_arg.to_lowercase().as_str() {
                                        "past" => {
                                            temp_news_date =
                                                Some(NewsDate::Specific(NewsType::Past))
                                        }
                                        "future" => {
                                            temp_news_date =
                                                Some(NewsDate::Specific(NewsType::Future))
                                        }
                                        _ => {
                                            error!(value = ?time_arg, param = "News Date", "No suitable enum found for parameter");
                                            operation_succesful = false;
                                        }
                                    }
                                }
                            } else {
                                match next_arg.to_lowercase().as_str() {
                                    "yesterday" => {
                                        temp_news_date = Some(NewsDate::Simple(NearDay::Yesterday))
                                    }
                                    "today" => {
                                        temp_news_date = Some(NewsDate::Simple(NearDay::Today))
                                    }
                                    "tomorrow" => {
                                        temp_news_date = Some(NewsDate::Simple(NearDay::Tomorrow))
                                    }
                                    _ => {
                                        error!(value = ?next_arg, param = "News Date", "No suitable enum found for parameter");
                                        operation_succesful = false;
                                    }
                                }
                            }

                            i += 1;
                        }
                    } else {
                        error!("Failed to get next argument for parameter");
                        operation_succesful = false;
                    }
                }
                "-NT" | "--news-type" => {
                    if let Some(next_arg) = next_arg {
                        if next_arg.starts_with("-") {
                            error!(param = "News Type", "Failed to get parameter value");
                            operation_succesful = false;
                        } else {
                            match next_arg.to_lowercase().as_str() {
                                "past" => news_type = NewsType::Past,
                                "future" => news_type = NewsType::Future,
                                "all" => news_type = NewsType::All,
                                _ => {
                                    error!(value = ?next_arg, param = "News Type", "No suitable enum found for parameter");
                                    operation_succesful = false;
                                }
                            }

                            i += 1;
                        }
                    } else {
                        error!("Failed to get next argument for parameter");
                        operation_succesful = false;
                    }
                }
                "--min-news-impact" => {
                    if let Some(next_arg) = next_arg {
                        if next_arg.starts_with("-") {
                            error!(param = "Min News Impact", "Failed to get parameter value");
                            operation_succesful = false;
                        } else {
                            match next_arg.to_lowercase().as_str() {
                                "noneconomic" => min_news_impact = NewsImpact::NonEconomic,
                                "lowimpact" => min_news_impact = NewsImpact::LowImpact,
                                "mediumimpact" => min_news_impact = NewsImpact::MediumImpact,
                                "highimpact" => min_news_impact = NewsImpact::HighImpact,

                                _ => {
                                    error!(value = ?next_arg, param = "Min News Impact", "No suitable enum found for parameter");
                                    operation_succesful = false;
                                }
                            }

                            i += 1;
                        }
                    } else {
                        error!("Failed to get next argument for parameter");
                        operation_succesful = false;
                    }
                }
                "--output-format" => {
                    if let Some(next_arg) = next_arg {
                        if next_arg.starts_with("-") {
                            error!(param = "Output Format", "Failed to get parameter value");
                            operation_succesful = false;
                        } else {
                            match next_arg.to_lowercase().as_str() {
                                "normal" => return_format = ReturnFormat::Normal,
                                "csv" => return_format = ReturnFormat::CSV,
                                "jsnormal" => return_format = ReturnFormat::JsNormal,
                                "jspretty" => return_format = ReturnFormat::JsPretty,
                                _ => {
                                    error!(value = ?next_arg, param = "Output Format", "No suitable enum found for parameter");
                                    operation_succesful = false;
                                }
                            }

                            i += 1;
                        }
                    } else {
                        error!("Failed to get next argument for parameter");
                        operation_succesful = false;
                    }
                }
                "-h" | "--help" => {
                    println!("{}", help_page);
                }
                _ => {
                    warn!(?arg, "Unknown parameter");
                }
            }

            i += 1;
        }
        trace!("The parameters were obtained successfully");

        if !operation_succesful {
            if !args.iter().any(|arg| arg == "-h" || arg == "--help") {
                print!("{}", help_page);
            }
            return Err(Box::new(ScriptError("Operation failed".to_string())) as Box<dyn Error>);
        } else {
            if !args.iter().any(|arg| arg == "-h" || arg == "--help") {
                news_date = match temp_news_date {
                    Some(date) => date,
                    None => {
                        error!(param = "News Date", "Required parameter not provided");
                        if !args.iter().any(|arg| arg == "-h" || arg == "--help") {
                            print!("{}", help_page);
                        }
                        return Err(Box::new(ScriptError(
                            "Required parameter not provided".to_string(),
                        )) as Box<dyn Error>);
                    }
                };
            } else {
                return Ok(());
            }
        }
        trace!("The parameters were checked successfully");
        debug!("Parameters Received");
    }

    let financial_news_url: String;
    let mut rng: ThreadRng = rand::rng();

    {
        match news_date {
            NewsDate::Simple(day) => {
                let mut target_date: chrono::DateTime<Local> = Local::now();
                let month_list: [&str; 12] = [
                    "jan", "feb", "mar", "apr", "may", "jun", "jul", "aug", "sep", "oct", "nov",
                    "dec",
                ];

                match day {
                    NearDay::Yesterday => {
                        target_date -= chrono::Duration::days(1);
                    }
                    NearDay::Today => {
                        // Date is already today
                    }
                    NearDay::Tomorrow => {
                        target_date += chrono::Duration::days(1);
                    }
                }

                let month_idx: usize = (target_date.month() - 1) as usize;
                let current_month_short = month_list.get(month_idx).unwrap_or(&"unknown");

                financial_news_url = format!(
                    "{}{}{}.{}",
                    financial_news_base_url,
                    current_month_short,
                    target_date.day(),
                    target_date.year()
                );
                info!(%financial_news_url, "Fetching financial news");
            }
            _ => {
                let _period: u8 = match news_date {
                    NewsDate::Period(p) => p,
                    _ => {
                        return Err(
                            Box::new(ScriptError("Unsupported news date type".to_string()))
                                as Box<dyn Error>,
                        );
                    }
                };
                let _time: NewsType = match news_date {
                    NewsDate::Specific(s) => s,
                    _ => {
                        return Err(
                            Box::new(ScriptError("Unsupported news date type".to_string()))
                                as Box<dyn Error>,
                        );
                    }
                };

                financial_news_url = String::from("");
            }
        }
    }

    // Get Webpage
    let client: Client = Client::new();
    let web_page: String = client
        .get(&financial_news_url)
        .header(USER_AGENT, get_random_user_agent(&mut rng))
        .header(
            COOKIE,
            "fftimeformat=1; fftimezone=Etc/UTC; fftimezoneoffset=0",
        )
        .send()
        .await
        .map_err(|e| ScriptError(format!("Failed to fetch URL: {}", e)))?
        .text()
        .await
        .map_err(|e| ScriptError(format!("Failed to read response body: {}", e)))?;

    let document: Html = Html::parse_document(&web_page);
    let row_selector: Selector =
        Selector::parse("tr.calendar__row:not(.calendar__row--day-breaker)")
            .map_err(|e| ScriptError(format!("Failed to parse row selector: {}", e)))?;

    let time_selector: Selector = Selector::parse(".calendar__time")
        .map_err(|e| ScriptError(format!("Failed to parse time selector: {}", e)))?;
    let currency_selector: Selector = Selector::parse(".calendar__currency")
        .map_err(|e| ScriptError(format!("Failed to parse currency selector: {}", e)))?;
    let impact_icon_selector: Selector = Selector::parse(".calendar__impact .icon")
        .map_err(|e| ScriptError(format!("Failed to parse impact selector: {}", e)))?;
    let event_title_selector: Selector = Selector::parse(".calendar__event-title")
        .map_err(|e| ScriptError(format!("Failed to parse event title selector: {}", e)))?;
    let actual_selector: Selector = Selector::parse(".calendar__actual span")
        .map_err(|e| ScriptError(format!("Failed to parse actual selector: {}", e)))?;
    let forecast_selector: Selector = Selector::parse(".calendar__forecast span")
        .map_err(|e| ScriptError(format!("Failed to parse forecast selector: {}", e)))?;
    let previous_selector: Selector = Selector::parse(".calendar__previous span")
        .map_err(|e| ScriptError(format!("Failed to parse previous selector: {}", e)))?;

    let mut events: Vec<CalendarEvent> = Vec::new();

    for row in document.select(&row_selector) {
        let event = CalendarEvent {
            time: row
                .select(&time_selector)
                .next()
                .map(|el| el.text().collect())
                .unwrap_or_default(),

            currency: row
                .select(&currency_selector)
                .next()
                .map(|el| el.text().collect())
                .unwrap_or_default(),

            impact: {
                let class_data: Vec<&str> = row
                    .select(&impact_icon_selector)
                    .next()
                    .and_then(|el| el.value().attr("class"))
                    .unwrap_or("")
                    .split_whitespace()
                    .map(|s| s.trim())
                    .collect();

                let mut result: NewsImpact = NewsImpact::NonEconomic;
                for class in class_data {
                    match class {
                        "icon--ff-impact-gra" => result = NewsImpact::NonEconomic,
                        "icon--ff-impact-yel" => result = NewsImpact::LowImpact,
                        "icon--ff-impact-ora" => result = NewsImpact::MediumImpact,
                        "icon--ff-impact-red" => result = NewsImpact::HighImpact,
                        _ => {}
                    }
                }

                result
            },

            event_title: row
                .select(&event_title_selector)
                .next()
                .map(|el| el.text().collect())
                .unwrap_or_default(),

            actual: row
                .select(&actual_selector)
                .next()
                .map(|el| el.text().collect())
                .unwrap_or_default(),

            forecast: row
                .select(&forecast_selector)
                .next()
                .map(|el| el.text().collect())
                .unwrap_or_default(),

            previous: row
                .select(&previous_selector)
                .next()
                .map(|el| el.text().take(1).collect())
                .unwrap_or_default(),
        };

        events.push(event);
    }

    match return_format {
        ReturnFormat::Normal => {
            println!("Time Currency Impact  Event Title  Actual Forecast Previous");
            for event in events {
                println!(
                    "{} {} {}  {}  {} {} {}",
                    event.time,
                    event.currency,
                    event.impact,
                    event.event_title,
                    event.actual,
                    event.forecast,
                    event.previous
                );
            }
        }
        ReturnFormat::CSV => {
            println!("time, currency, impact, event_title, actual, forecast, previous");
            for event in events {
                println!(
                    "{}, {}, {}, {}, {}, {}, {}",
                    event.time,
                    event.currency,
                    event.impact,
                    event.event_title,
                    event.actual,
                    event.forecast,
                    event.previous
                );
            }
        }
        ReturnFormat::JsNormal => {
            let js_string: String = serde_json::to_string(&events)
                .map_err(|e| ScriptError(format!("JSON serialization error: {}", e)))?;
            println!("{}", js_string);
        }
        ReturnFormat::JsPretty => {
            let js_string: String = serde_json::to_string_pretty(&events)
                .map_err(|e| ScriptError(format!("JSON serialization error: {}", e)))?;
            println!("{}", js_string);
        }
    }

    Ok(())
}
