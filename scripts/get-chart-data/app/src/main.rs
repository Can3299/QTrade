use std::env;
use std::process::ExitCode;

use tracing_subscriber;
use tracing::{trace, debug, info, warn, error, level_filters::LevelFilter};
use serde_json;
use binance_api;


const APP_NAME: &str = env!("CARGO_PKG_NAME");
const APP_DESCRIPTION: &str = env!("CARGO_PKG_DESCRIPTION");
const APP_AUTHORS: &str = env!("CARGO_PKG_AUTHORS");
const APP_VERSION: &str = env!("CARGO_PKG_VERSION");


#[tokio::main]
async fn main() -> ExitCode {
    let log_level = match env::var("LOG_LEVEL") {
        Ok(level) => match level.to_uppercase().as_str() {
            "OFF" => LevelFilter::OFF,
            "TRACE" => LevelFilter::TRACE,
            "DEBUG" => LevelFilter::DEBUG,
            "INFO" => LevelFilter::INFO,
            "WARN" => LevelFilter::WARN,
            "ERROR" => LevelFilter::ERROR,
            _ => {
                eprintln!("Invalid LOG_LEVEL: \"{}\". Valid: OFF, TRACE, DEBUG, INFO, WARN, ERROR", level);
                std::process::exit(1);
            }
        },
        Err(_) => LevelFilter::INFO,
    };
    tracing_subscriber::fmt()
        .with_max_level(log_level)
        .init();


    // Parameters
    enum ReturnFormat {
        Simple,
        Detailed,
        Normal,
        Extended,
    }
    enum ReturnJsonFormat {
        Normal,
        Pretty,
    }
    let mut exchange: Option<String> = None;
    let mut timeframe: Option<binance_api::KlinesIntervalEnum> = None;
    let mut data_amount: Option<i32> = None;
    let mut data_start_time: Option<i64> = None;
    let mut data_end_time: Option<i64> = None;
    let mut return_format: [ReturnFormat; 2] = [ReturnFormat::Simple, ReturnFormat::Normal];
    let mut return_json_format: ReturnJsonFormat = ReturnJsonFormat::Pretty;
    let mut file_path: Option<String>;

    // Get Parameters
    {
        let help_page: String = format!(
        "{} - {}\n{}\n{}",
        APP_NAME,
        APP_VERSION,
        APP_DESCRIPTION,
r##"// -E / --exchange  <string>
// -T / --timeframe
// -DA / --data-amount  <integer-i32>
// -ST / --start-time  <timestamp-i64>
// -ET / --end-time  <timestamp-i64>
// --format  <enum(Simple/Detailed)> <enum(Normal/Extended)>
// --js-format  <enum(Normal/Pretty)>
// --file-path  <string>
// -h / --help  ?<arg>                                         // Provides information about the operation of the program"##
        );
        let args: Vec<String> = env::args().collect();
        let mut operation_succesful: bool = true;

        let mut i: usize = 1;  // Pass App Name
        while i < args.len() - 1 {
            let arg: &String = &args[i];
            let next_arg: &String = &args[i + 1];

            if arg == "--exchange" || arg == "-E" {
                if next_arg.starts_with("-") {
                    error!("Failed to get \"Exchange\" from the paramters");
                    operation_succesful = false;
                } else {
                    exchange = Some(next_arg.clone().trim().to_uppercase());
                    i += 1;
                }

            } else if arg == "--timeframe" || arg == "-T" {
                if next_arg.starts_with("-") {
                    error!("Failed to get \"Timeframe\" from the paramters");
                    operation_succesful = false;
                } else {
                    match next_arg.as_str() {
                        "1s" => timeframe = Some(binance_api::KlinesIntervalEnum::Sec1),
                        "1m" => timeframe = Some(binance_api::KlinesIntervalEnum::Min1),
                        "3m" => timeframe = Some(binance_api::KlinesIntervalEnum::Min3),
                        "5m" => timeframe = Some(binance_api::KlinesIntervalEnum::Min5),
                        "15m" => timeframe = Some(binance_api::KlinesIntervalEnum::Min15),
                        "30m" => timeframe = Some(binance_api::KlinesIntervalEnum::Min30),
                        "1h" => timeframe = Some(binance_api::KlinesIntervalEnum::Hour1),
                        "2h" => timeframe = Some(binance_api::KlinesIntervalEnum::Hour2),
                        "4h" => timeframe = Some(binance_api::KlinesIntervalEnum::Hour4),
                        "6h" => timeframe = Some(binance_api::KlinesIntervalEnum::Hour6),
                        "8h" => timeframe = Some(binance_api::KlinesIntervalEnum::Hour8),
                        "12h" => timeframe = Some(binance_api::KlinesIntervalEnum::Hour12),
                        "1d" => timeframe = Some(binance_api::KlinesIntervalEnum::Day1),
                        "3d" => timeframe = Some(binance_api::KlinesIntervalEnum::Day3),
                        "1w" => timeframe = Some(binance_api::KlinesIntervalEnum::Week1),
                        "1M" => timeframe = Some(binance_api::KlinesIntervalEnum::Month1),
                        _ => {
                            error!("The \"timeframe\" parameter does not match the supported timeframes");
                            operation_succesful = false;
                        },
                    }
                    i += 1;
                }

            } else if arg == "--data-amount" || arg == "-DA" {
                if next_arg.starts_with("-") || next_arg.trim().parse::<i32>().is_err() {
                    error!("Failed to get \"Data Amount\" from the paramters or failed to convert data");
                    operation_succesful = false;
                } else {
                    data_amount = Some(next_arg.trim().parse::<i32>().unwrap());
                    i += 1;
                }

            } else if arg == "--start-time" || arg == "-ST" {
                if next_arg.starts_with("-") || next_arg.trim().parse::<i64>().is_err() {
                    error!("Failed to get \"Start Time\" from the paramters or failed to convert data");
                    operation_succesful = false;
                } else {
                    data_start_time = Some(next_arg.trim().parse::<i64>().unwrap());
                    i += 1;
                }

            } else if arg == "--end-time" || arg == "-ET" {
                if next_arg.starts_with("-") || next_arg.trim().parse::<i64>().is_err() {
                    error!("Failed to get \"End Time\" from the paramters or failed to convert data");
                    operation_succesful = false;
                } else {
                    data_end_time = Some(next_arg.trim().parse::<i64>().unwrap());
                    i += 1;
                }

            } else if arg == "--format" {
                if next_arg.starts_with("-") {
                    error!("Failed to get \"Format\" from the paramters or failed to convert data");
                    operation_succesful = false;
                } else {
                    let mut format_one_found: bool = true;
                    let format_one: String = next_arg.trim().to_lowercase();
                    debug!(?format_one, "Format One value");
                    match format_one.as_str() {
                        "simple" => return_format[0] = ReturnFormat::Simple,
                        "detailed" => return_format[0] = ReturnFormat::Detailed,
                        "normal" => return_format[1] = ReturnFormat::Normal,
                        "extended" => return_format[1] = ReturnFormat::Extended,
                        _ => {
                            warn!("Failed to convert first \"Format\" data");
                            format_one_found = false;
                        }
                    }
                    i += 1;

                    if args.get(i + 1).map_or(true, |s| s.starts_with("-")) {
                        if !format_one_found {
                            error!("Failed to get \"Format\" from the paramters or failed to convert data");
                            operation_succesful = false;
                        } else {
                            warn!("Failed to get \"Format\" from the paramters or failed to convert data");
                            continue;
                        }
                    } else {
                        let format_two: String = args[i + 1].trim().to_lowercase();
                        debug!(?format_two, "Format Two value");
                        match format_two.as_str() {
                            "simple" => return_format[0] = ReturnFormat::Simple,
                            "detailed" => return_format[0] = ReturnFormat::Detailed,
                            "normal" => return_format[1] = ReturnFormat::Normal,
                            "extended" => return_format[1] = ReturnFormat::Extended,
                            _ => {
                                if !format_one_found {
                                    error!("Failed to convert second \"Format\" data");
                                    operation_succesful = false;
                                } else {
                                    warn!("Failed to convert second \"Format\" data");
                                }
                            } 
                        }
                        i += 1;
                    }
                }

            } else if arg == "--js-format" {
                if next_arg.starts_with("-") {
                    error!("Failed to get \"Json Format\" from the paramters or failed to convert data");
                    operation_succesful = false;
                } else {
                    let js_format: String = next_arg.trim().to_lowercase();
                    debug!(?js_format, "JS format value");
                    match js_format.as_str() {
                        "normal" => return_json_format = ReturnJsonFormat::Normal,
                        "pretty" => return_json_format = ReturnJsonFormat::Pretty,
                        _ => {
                            warn!("Failed to convert first \"Json Format\" data");
                        }
                    }
                    i += 1;
                }

            } else if arg == "--file-path" {
                if next_arg.starts_with("-") {
                    operation_succesful = false;
                } else {
                    file_path = Some(next_arg.clone());
                    i += 1;
                }

            } else if arg == "--help" || arg == "-h" {
                println!("{}", help_page);
            } else {
                warn!("Unknown parameter: {}", arg);
            }


            if !operation_succesful {
                println!("{}", help_page);
                std::process::exit(1);
            }
            i += 1;
        }
        trace!("The parameters were obtained successfully");


        // Check Configuration
        if !args.contains(&"--help".to_string()) && !args.contains(&"-h".to_string()) {
            let mut any_error: bool = false;
            if exchange.is_none() {
                error!("Please set \"Exchange\" with parameters");
                any_error = true;
            }

            if timeframe.is_none() {
                error!("Please set \"Timeframe\" with parameters");
                any_error = true;
            }

            if data_amount.is_none() && (data_start_time.is_none() || data_end_time.is_none()) {
                error!("Please set \"Data Amount\" or \"Data Start Time\" and \"Data End Time\" with parameters");
                any_error = true;
            }


            if any_error {
                println!("{}", help_page);
                std::process::exit(1);
            }
        } else {
            println!("{}", help_page);
            return ExitCode::SUCCESS;
        }
        trace!("The parameters were checked successfully");
        debug!("Parameters Received");

    }


    let data: binance_api::ReturnDataType  = binance_api::get_binance_klines_spot(exchange.unwrap(), timeframe.unwrap(), data_amount, data_start_time, data_end_time, binance_api::DataStruct { data_type: binance_api::DataType::Simple, data_format: binance_api::DataFormat::Normal }).await.unwrap();

    println!("Json Data");
    println!("==========================");
    match return_json_format {
        ReturnJsonFormat::Normal => {
            let data_string: String = match &data {
                binance_api::ReturnDataType::Simple(d) => serde_json::to_string(d),
                binance_api::ReturnDataType::Detailed(d) => serde_json::to_string(d),
            }.unwrap();

            println!("{}", data_string);
        }
        ReturnJsonFormat::Pretty => {
            let data_string_pretty: String = match &data {
                binance_api::ReturnDataType::Simple(d) => serde_json::to_string_pretty(d),
                binance_api::ReturnDataType::Detailed(d) => serde_json::to_string_pretty(d),
            }.unwrap();

            println!("{}", data_string_pretty);
        }
    }


    return ExitCode::SUCCESS;
}
