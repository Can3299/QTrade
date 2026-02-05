use anyhow::Result;
use std::env;
use std::fs::File;
use std::io::{BufRead, BufReader, Seek, SeekFrom};
use tokio::time::{Duration, sleep};
use tracing::{trace, debug, info, warn, error};

use binance_sdk::config::ConfigurationRestApi;
use binance_sdk::logger;
use binance_sdk::spot::{SpotRestApi, rest_api::AllOrdersParams};

// For performance, we are searching via Iterator instead of Vec
fn extract_number_after(text: &str, target: &str) -> Option<i64> {
    text.split_whitespace()
        .skip_while(|&word| word != target)
        .nth(1)
        .and_then(|s| s.parse().ok())
}

// Result for error handling, &str (string slice) for performance
async fn get_latest_order(
    api_key: &str,
    api_secret: &str,
    exchange: &str,
) -> Result<Option<String>> {
    let rest_conf = ConfigurationRestApi::builder()
        .api_key(api_key.to_string())
        .api_secret(api_secret.to_string())
        .build()?;

    let rest_client = SpotRestApi::production(rest_conf);
    let params = AllOrdersParams::builder(exchange.to_string()).build()?;

    let response = rest_client
        .all_orders(params)
        .await
        .unwrap_or_else(|e| {
            error!(?e, "API request failed:");
            std::process::exit(1);
        });
    let data = response.data().await?;

    // Struck to Json String
    let last_order_json = data
        .last()
        .map(|order| serde_json::to_string(order))
        .transpose()?; // Converts Result<Option<String>> 

    Ok(last_order_json)
}

#[tokio::main] // Required for asynchronous operation
async fn main() -> Result<()> {
    logger::init();
    // Configuration
    let exchange = "BTCUSDC";
    let path = "./data/QTrade.log";
    let searched_prefix = "New Position Info";
    let target_keyword = "Index:";

    // Get API keys from env
    let api_key = env::var("API_KEY").unwrap_or_else(|e| {
        error!(?e, "API_KEY environment variable not found:");
        std::process::exit(1);
    });
    let api_secret = env::var("API_SECRET").unwrap_or_else(|e| {
        error!(?e, "API_SECRET environment variable not found:");
        std::process::exit(1);
    });

    let mut file = File::open(path).unwrap_or_else(|e| {
        error!(?e, "Log file could not be opened: {}: ", path);
        std::process::exit(1);
    });
    let mut pos = file.seek(SeekFrom::End(0))?;

    // Get the Latest Order
    let mut latest_order = get_latest_order(&api_key, &api_secret, exchange).await?;

    info!("|| Tracking started: {}", path);
    debug!("|  Exchange: {}", exchange);
    debug!("|  Searched Prefix: {}", searched_prefix);
    debug!("|  Target Keyword: {}", target_keyword);
    debug!("");
    debug!("|  API Key: Found");
    debug!("|  API Secret: Found");
    println!("");
    println!("");


    loop {
        trace!("Check File loop started");
        let metadata = file.metadata()?;
        let len = metadata.len();

        if len > pos {
            file.seek(SeekFrom::Start(pos))?;
            let reader = BufReader::new(&file);

            for line in reader.lines() {
                trace!("New Line found");
                let line = line?;
                if line.contains(searched_prefix) {
                    trace!("Prefix found");
                    if let Some(order_id) = extract_number_after(&line, target_keyword) {
                        info!(?order_id, "|| Order ID detected in the log");

                        // Check from API
                        match get_latest_order(&api_key, &api_secret, exchange).await {
                            Ok(Some(new_order)) if Some(new_order.clone()) != latest_order => {
                                info!(?new_order, "|  New Order created");
                                latest_order = Some(new_order);
                            }
                            Ok(_) => info!("|  Order not changed or data could not be retrieved"),
                            Err(e) => warn!("|  API error: {:?}", e),
                        }
                    }
                }
            }
            pos = len;
        } else if len < pos {
            // Log rotation status: Return to beginning if file size decreases
            trace!("File size decreased, returning to the top");
            pos = file.seek(SeekFrom::Start(0))?;
        }

        sleep(Duration::from_secs(15)).await;
    }
}
